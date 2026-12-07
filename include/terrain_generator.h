// Terrain_generator: the scene's terrain object. Reconstructed destructor;
// members listed at their absolute offsets (the object is ~16 MB).

#ifndef WBRE_TERRAIN_GENERATOR_H
#define WBRE_TERRAIN_GENERATOR_H

#include <cstddef>
#include <cmath>
#include <utility>
#include <vector>

#include "../src/rgl/rgl_body.h"
#include "../src/rgl/rgl_body_part.h"
#include "../src/rgl/rgl_entity.h"
#include "../src/rgl/rgl_gl_common.h"
#include "../src/rgl/rgl_mesh_lod.h"
#include "../src/rgl/rgl_scene.h"
#include "../src/rgl/rgl_shadowmap.h"
#include "../src/rgl/rgl_terrain_map.h"
#include "../src/rgl/rgl_string.h"

class rglStrategic_entity;

// The target calls the out-of-line weak instantiation of emplace_back.
extern template void
std::vector<directx_thread_call>::emplace_back<directx_thread_call>(directx_thread_call &&);

extern rglShadowmap rgl_shadow_map;

// Queue deferred DirectX call #0x18 under the call-vector critical section and
// drain the queue (the target's unnamed static helper in this TU).
static void terrain_generator_wait_directx()
{
    using_call_vectors_cs.enter(true);
    {
        directx_thread_call call;
        call.code = 0x18;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
    using_call_vectors_cs.leave(true);
    wait_directx_operations();
}

// A heap pointer freed (when non-null) by its owner's destruction.
class Terrain_owned_ptr
{
  public:
    inline ~Terrain_owned_ptr()
    {
        if (m_ptr)
            ::operator delete(m_ptr);
    }

    void *m_ptr; // heap-allocated, freed in destructor
};

// A counted heap buffer: the count is zeroed and the buffer freed on
// destruction.
class Terrain_counted_ptr
{
  public:
    inline ~Terrain_counted_ptr()
    {
        m_count = 0;
        if (m_ptr)
            ::operator delete(m_ptr);
    }

    int m_count; // 0x00 zeroed in destructor
    void *m_ptr; // 0x08 heap-allocated, freed in destructor
};

// One flora slot: a name string plus padding; 0xc0 bytes.
class Terrain_flora_slot
{
  public:
    rglString m_name; // 0x000
    char pad_98[0xc0 - 0x98];
};

// One slot of a Flora_kind's body array; 0xd0 bytes. Holds the spawned meta
// mesh, the source body (optionally its collision shape) and the slot's two
// light directions.
struct Flora_kind_slot
{
    rglString name;            // 0x000
    rglMeta_mesh *m_meta_mesh; // 0x098
    rglBody *m_body;           // 0x0a0
    rglBody_part *m_body_part; // 0x0a8
    rglVec3 dir_a;             // 0x0b0 light direction a
    rglVec3 dir_b;             // 0x0c0 light direction b (ends the 0xd0-byte slot)

    inline ~Flora_kind_slot()
    {
        if (m_body_part)
        {
            delete m_body_part;
            m_body_part = 0;
        }
        rglMeta_mesh *meta_mesh = m_meta_mesh;
        m_body = 0;
        if (meta_mesh)
        {
            delete meta_mesh;
            m_meta_mesh = 0;
        }
    }
};

// One entry of the global flora-kind table; 0xb8 bytes.
struct Flora_kind
{
    rglString name; // 0x000
    union
    {
        unsigned long long flags; // 0x098
        struct
        {
            unsigned char flag_98; // 0x098
            unsigned char flag_99; // 0x099
            unsigned char flag_9a; // 0x09a
            unsigned char flag_9b; // 0x09b
            char pad_9c[0xa0 - 0x9c];
        };
    };
    int m_a0;                 // 0x0a0
    char pad_a4[0xb0 - 0xa4]; // 0x0a4
    Flora_kind_slot *m_b0;    // 0x0b0

    // WBRE_EQUIV _ZN10Flora_kindD1Ev: identical destruction sequence; the inlined
    // vector cleanup loop hoists the index reset above the size test (scheduling only).
    // WBRE_EQUIV _ZN10Flora_kindD2Ev: see D1.
    inline ~Flora_kind()
    {
        delete[] m_b0;
    }
};

// One flora instance in a Placed_flora_set; 0xb8 bytes.
struct Placed_flora
{
    int m_kind;               // 0x00
    int m_grid_x;             // 0x04 flora grid column
    int m_grid_y;             // 0x08 flora grid row
    int m_at_0c;              // 0x0c zeroed on placement
    char pad_10[0x14 - 0x10]; // 0x10
    rglMatrix_frame m_frame;  // 0x14
    rglVec3 m_scale;          // 0x54
    int m_rand;               // 0x64
    char pad_68[0x70 - 0x68]; // 0x68
    rglMesh *m_mesh;          // 0x70 flora mesh (pair entry 0; filled by the grass-entity setup)
    char pad_78[0x90 - 0x78]; // 0x78
    int m_corner_start;       // 0x90 first corner of the shaded range (pair entry 0)
    char pad_94[0xa0 - 0x94]; // 0x94
    int m_corner_end;         // 0xa0 one past the last corner of the shaded range (pair entry 0)
    char pad_a8[0xb0 - 0xa4]; // 0xa4
    int m_pad_b0;             // 0xb0 mesh/corner-range pair count (zeroed on placement, 1 once set up)
    unsigned char m_shade;    // 0xb4
    char pad_b5[0xb8 - 0xb5]; // 0xb5
};

// A lazily allocated array of placed flora instances.
struct Placed_flora_set
{
    int m_count;              // 0x00
    char pad_04[0x08 - 0x04]; // 0x04
    Placed_flora *m_data;     // 0x08
    int m_capacity;           // 0x10
    int m_at_0x14;            // 0x14
};

extern Flora_kind *flora_kinds;
extern int num_flora_kinds;
extern int rgl_disable_moveable_flag_optimization;

// Index of the flora kind named `name`, or 0 when no kind matches. A valid
// `hint` index is checked first.
// WBRE_EQUIV _Z22get_flora_kind_by_nameRK9rglStringi: same logic and block
// layout except the loop-exit compare: the do-while bottom test encodes as
// cmp i,num/jge here vs the target's cmp num,i/jle, and the entry guard test
// sits one block earlier in the target.
inline int get_flora_kind_by_name(const rglString &name, int hint)
{
    if (hint >= 0 && hint < num_flora_kinds && flora_kinds[hint].name.same_as(name))
        return hint;
    int i = 0;
    if (num_flora_kinds > 0)
    {
        do
        {
            if (flora_kinds[i].name.same_as(name))
                return i;
            i++;
        } while (i < num_flora_kinds);
    }
    return 0;
}

class Terrain_generator
{
  public:
    // Members destroy in reverse declaration order: the owned pointers at
    // 0xfb8880/0xfb8868/0xfb8848, the string at 0xfb8768, the counted
    // buffers, then the flora slots from 0xb58 down to 0x18.
    inline ~Terrain_generator() {}

    // Move the terrain's collision body into the running Havok world: drop any
    // entity already registered for it, build the MOPP shape from the collision
    // tree, allocate and construct an hkpRigidBody from the per-thread Havok
    // router, register it with the terrain collision filter, and drop the
    // references the world and the local creation each held.
    // Left declaration-only: the target reaches its per-thread Havok router
    // through a TLS pointer (fs: read via a GOT slot) and the gate's comparator
    // rejects the TPOFF relocation (precedent: rglPhysicsManager::create_physics_world);
    // defining it here would also break leave_edit_mode's EQUIV fuzz in
    // mission_editor.h, which currently executes the target's body through the
    // undefined call.
    void transfer_to_havok();

    // One cell of the track grid at 0xb68: 0x94 bytes, indexed [x][y] with an
    // x-stride of 0x911c (251 cells) and a y-stride of 0x94.
    struct Track_cell
    {
        char pad_00[0x08]; // 0x00
        float px;          // 0x08 cell origin x
        float py;          // 0x0c cell origin y
        char pad_10[0x24 - 0x10];
        int flags; // 0x24 cell flags (mask tested, OR-ed in)
        char pad_28[0x38 - 0x28];
        float cross_sum; // 0x38 accumulated cross term
        float dot_sum;   // 0x3c accumulated dot term
        float dir_x;     // 0x40 averaged direction x
        float dir_y;     // 0x44 averaged direction y
        char pad_48[0x94 - 0x48];
    };

    inline Track_cell *track_cell(int x, int y) const
    {
        return reinterpret_cast<Track_cell *>(
            const_cast<char *>(reinterpret_cast<const char *>(this) + 0xb68) + (long long)x * 0x911c +
            (long long)y * 0x94);
    }

    // Compute the per-vertex normals of the terrain grid. Four passes over the
    // (w + 1) x (h + 1) cell grid (cell (x, y) = 0xb68 + x * 0x911c + y * 0x94,
    // 0x94-byte cells; the position lives at cell + 0x08 and the normal
    // accumulator at cell + 0x28):
    //   1. for every cell (x = 0..w-1, y = 1..h) compute the two half-quad
    //      (flip) face normals from the cell's corner positions and store them
    //      in the vertex grid at 0x8e51f0 (row y - 1): one (x, y) there holds
    //      a flag int 12 bytes below and two 16-byte normal slots (y stride
    //      0x70, x stride 0x6d60); the flag picks the corner set (the
    //      diagonal split).
    //   2. zero every cell's normal accumulator (x = 0..w, y = 0..h).
    //   3. splat each face normal into its three triangle-corner accumulators.
    //   4. normalize every accumulator; a near-zero one becomes the unit y axis.
    // WBRE_EQUIV _ZN17Terrain_generator15compute_normalsEv: identical statements, sqrtf calls, offsets (0x8e51f0 vertex grid with the flag at -0xc, y stride 0x70 / x stride 0x6d60; 0xb70 positions and 0xb90 accumulators, x stride 0x911c / y stride 0x94), corner sets per (flag, flip), loop bounds (incl. the h<0 early-out and the h==0 pass-2/pass-4-only path) and float operation order; the target materialises the six corner ints in a stack buffer shared by all four variants, spills more xmm registers around the sqrtf() calls (frame 0xa8 vs 0x68) and rotates the loop blocks (1539B vs 1701B).
    inline void compute_normals()
    {
        int w = m_0b60;
        int h = m_0b64;
        char *base = reinterpret_cast<char *>(this);
        for (int y = 1; y <= h; ++y)
        {
            for (int x = 0; x < w; ++x)
            {
                char *slot = base + 0x8e51f0 + (y - 1) * 0x70 + x * 0x6d60;
                int flag = *reinterpret_cast<int *>(slot - 0xc);
                for (int flip = 0; flip < 2; ++flip)
                {
                    // Triangle corners (cell coords), (x, y) interleaved; the
                    // flag selects the diagonal split of the quad (y - 1 row).
                    int ab[6];
                    if (flag != 0)
                    {
                        if (flip == 0)
                        {
                            ab[0] = x;
                            ab[1] = y - 1;
                            ab[2] = x + 1;
                            ab[3] = y - 1;
                            ab[4] = x + 1;
                            ab[5] = y;
                        }
                        else
                        {
                            ab[0] = x;
                            ab[1] = y - 1;
                            ab[2] = x + 1;
                            ab[3] = y;
                            ab[4] = x;
                            ab[5] = y;
                        }
                    }
                    else
                    {
                        if (flip == 0)
                        {
                            ab[0] = x + 1;
                            ab[1] = y - 1;
                            ab[2] = x;
                            ab[3] = y;
                            ab[4] = x;
                            ab[5] = y - 1;
                        }
                        else
                        {
                            ab[0] = x + 1;
                            ab[1] = y - 1;
                            ab[2] = x + 1;
                            ab[3] = y;
                            ab[4] = x;
                            ab[5] = y;
                        }
                    }
                    const rglVec3 *pa = reinterpret_cast<const rglVec3 *>(
                        base + 0xb70 + (long long)ab[0] * 0x911c + (long long)ab[1] * 0x94);
                    const rglVec3 *pb = reinterpret_cast<const rglVec3 *>(
                        base + 0xb70 + (long long)ab[2] * 0x911c + (long long)ab[3] * 0x94);
                    const rglVec3 *pc = reinterpret_cast<const rglVec3 *>(
                        base + 0xb70 + (long long)ab[4] * 0x911c + (long long)ab[5] * 0x94);
                    float ux = pb->x - pa->x;
                    float uy = pb->y - pa->y;
                    float uz = pb->z - pa->z;
                    float vx = pc->x - pa->x;
                    float vy = pc->y - pa->y;
                    float vz = pc->z - pa->z;
                    float nx = uy * vz - uz * vy;
                    float ny = uz * vx - vz * ux;
                    float nz = ux * vy - vx * uy;
                    float len = sqrtf(nx * nx + ny * ny + nz * nz);
                    rglVec3 *out = reinterpret_cast<rglVec3 *>(slot + flip * 0x10);
                    if (len > 1e-10f)
                    {
                        float inv = 1.0f / len;
                        out->x = nx * inv;
                        out->y = ny * inv;
                        out->z = inv * nz;
                    }
                    else
                    {
                        out->x = 0.0f;
                        out->y = 1.0f;
                        out->z = 0.0f;
                    }
                }
            }
        }
        for (int y = 0; y <= h; ++y)
        {
            for (int x = 0; x <= w; ++x)
            {
                float *acc =
                    reinterpret_cast<float *>(base + 0xb90 + (long long)x * 0x911c + (long long)y * 0x94);
                acc[0] = 0.0f;
                acc[1] = 0.0f;
                acc[2] = 0.0f;
            }
        }
        for (int y = 1; y <= h; ++y)
        {
            for (int x = 0; x < w; ++x)
            {
                char *slot = base + 0x8e51f0 + (y - 1) * 0x70 + x * 0x6d60;
                int flag = *reinterpret_cast<int *>(slot - 0xc);
                for (int flip = 0; flip < 2; ++flip)
                {
                    int ab[6];
                    if (flag != 0)
                    {
                        if (flip == 0)
                        {
                            ab[0] = x;
                            ab[1] = y - 1;
                            ab[2] = x + 1;
                            ab[3] = y - 1;
                            ab[4] = x + 1;
                            ab[5] = y;
                        }
                        else
                        {
                            ab[0] = x;
                            ab[1] = y - 1;
                            ab[2] = x + 1;
                            ab[3] = y;
                            ab[4] = x;
                            ab[5] = y;
                        }
                    }
                    else
                    {
                        if (flip == 0)
                        {
                            ab[0] = x + 1;
                            ab[1] = y - 1;
                            ab[2] = x;
                            ab[3] = y;
                            ab[4] = x;
                            ab[5] = y - 1;
                        }
                        else
                        {
                            ab[0] = x + 1;
                            ab[1] = y - 1;
                            ab[2] = x + 1;
                            ab[3] = y;
                            ab[4] = x;
                            ab[5] = y;
                        }
                    }
                    const rglVec3 &n = *reinterpret_cast<const rglVec3 *>(slot + flip * 0x10);
                    for (int k = 0; k < 3; ++k)
                    {
                        float *acc = reinterpret_cast<float *>(base + 0xb90 + (long long)ab[k * 2] * 0x911c +
                                                               (long long)ab[k * 2 + 1] * 0x94);
                        acc[0] = acc[0] + n.x;
                        acc[1] = n.y + acc[1];
                        acc[2] = n.z + acc[2];
                    }
                }
            }
        }
        for (int y = 0; y <= h; ++y)
        {
            for (int x = 0; x <= w; ++x)
            {
                float *acc =
                    reinterpret_cast<float *>(base + 0xb90 + (long long)x * 0x911c + (long long)y * 0x94);
                float nx = acc[0];
                float ny = acc[1];
                float nz = acc[2];
                float len2 = nz * nz + (ny * ny + nx * nx);
                float len = sqrtf(len2);
                if (len > 1e-10f)
                {
                    float inv = 1.0f / len;
                    acc[0] = nx * inv;
                    acc[1] = ny * inv;
                    acc[2] = inv * nz;
                }
                else
                {
                    acc[0] = 0.0f;
                    acc[1] = 1.0f;
                    acc[2] = 0.0f;
                }
            }
        }
    }

    // Widen the tracked paths one step: for every cell of the (w + 1) x (h + 1)
    // grid, average the direction vectors of the marked neighbours (those whose
    // flags pass `mask`), remember the result in `marked`, and finally OR
    // `add_flags` into every marked cell.
    // WBRE_WIP _ZN17Terrain_generator17step_enlarge_pathEiii: identical statements, calls (sqrtf), loop bounds (x<=w, y<=h, including the empty inner loop when w<0), marked[] layout ([x][y], 0x3ec/4 strides), field offsets and float operation order; GCC 5.4 keeps the two grid pointers in different callee-saved registers, spills four xmm registers around the sqrtf() call instead of three (frame 0x3d8e8 vs 0x3d8c8) and encodes the neighbour bounds test as a not/shr+setle pair instead of two branches per axis. [demoted seed=0xab04bd88159b6551: run #1 (small): stop mismatch: target=steps vs ours=ret]
    inline void step_enlarge_path(int mask, int mode, int add_flags)
    {
        // Neighbour offsets, (dx, dy) interleaved, indexed by direction.
        static const int dirs[16] = {0, 1, 1, 1, 1, 0, 1, -1, 0, -1, -1, -1, -1, 0, -1, 1};
        int sel[8];
        int n_sel;
        if (mode == 1)
        {
            sel[0] = 2;
            sel[1] = 4;
            sel[2] = 5;
            sel[3] = 6;
            n_sel = 4;
        }
        else
        {
            for (int i = 0; i < 8; i++)
                sel[i] = i;
            n_sel = 8;
        }
        int w = m_0b60;
        int h = m_0b64;
        int marked[251][251]; // [x][y]: 1 when this cell got a direction this step
        for (int y = 0; y <= h; y++)
            for (int x = 0; x <= w; x++)
                marked[x][y] = 0;
        for (int y = 0; y <= h; y++)
        {
            for (int x = 0; x <= w; x++)
            {
                Track_cell *cell = track_cell(x, y);
                float sum_x = 0.0f;
                float sum_y = 0.0f;
                float sum_cross = 0.0f;
                float sum_dot = 0.0f;
                int count = 0;
                for (int i = 0; i < n_sel; i++)
                {
                    int nx = dirs[sel[i] * 2] + x;
                    int ny = dirs[sel[i] * 2 + 1] + y;
                    if (nx < 0 || nx > w || ny < 0 || ny > h)
                        continue;
                    Track_cell *n = track_cell(nx, ny);
                    if ((n->flags & mask) == 0)
                        continue;
                    count++;
                    float dy = cell->py - n->py;
                    float dx = cell->px - n->px;
                    sum_x += n->dir_x;
                    sum_y += n->dir_y;
                    sum_cross += n->dir_y * (dx * 0.3f) - n->dir_x * (dy * 0.3f) + n->cross_sum;
                    sum_dot += dy * 0.3f * n->dir_y + dx * 0.3f * n->dir_x + n->dot_sum;
                }
                if (count != 0)
                {
                    marked[x][y] = 1;
                    float f = 1.0f / (float)count;
                    float vx = f * sum_x;
                    float vy = sum_y * f;
                    float ax = sum_cross * f;
                    float ay = sum_dot * f;
                    cell->dir_y = vy;
                    cell->cross_sum = ax;
                    cell->dir_x = vx;
                    cell->dot_sum = ay;
                    float len = sqrtf(vx * vx + vy * vy);
                    if (len > 0.0f)
                    {
                        cell->dir_x = vx / len;
                        cell->dir_y = vy / len;
                    }
                    else
                    {
                        cell->dir_x = 0.0f;
                        cell->dir_y = 1.0f;
                    }
                }
            }
        }
        if (add_flags != 0)
        {
            for (int y = 0; y <= h; y++)
                for (int x = 0; x <= w; x++)
                    if (marked[x][y])
                        track_cell(x, y)->flags |= add_flags;
        }
    }

    // Place one extra flora instance of `kind` at the end of `set`'s lazily
    // allocated array, converting the world-space origin to flora grid
    // coordinates clamped to the grid dimensions.
    // WBRE_EQUIV _ZN17Terrain_generator24place_extra_flora_to_setER16Placed_flora_setiRK15rglMatrix_frameRK7rglVec3ib: identical semantics (verified through place_extra_flora's EQUIV fuzz); GCC 5.4 assigns count/capacity to the opposite callee-saved registers, inverts the entry branch, hoists the shade load and lays out the float-conversion blocks differently (498B vs 501B).
    __attribute__((noinline)) inline void place_extra_flora_to_set(Placed_flora_set &set, int kind,
                                                                   const rglMatrix_frame &frame,
                                                                   const rglVec3 &scale, int rand_seed,
                                                                   bool shade)
    {
        if (set.m_count >= set.m_capacity)
            return;
        if (set.m_data == 0)
            set.m_data = new Placed_flora[set.m_capacity];
        Placed_flora *flora = &set.m_data[set.m_count];
        flora->m_pad_b0 = 0;
        flora->m_kind = kind;
        float terrain_scale = m_0f921b0;
        float fx = frame.o.x / terrain_scale;
        if (fx <= 0.0f)
            fx -= 0.9999999f;
        int gx = (int)fx;
        if (gx < 0)
            gx = 0;
        else if (m_0b60 <= gx)
            gx = m_0b60 - 1;
        float fy = frame.o.y / terrain_scale;
        if (fy <= 0.0f)
            fy -= 0.9999999f;
        int gy = (int)fy;
        if (gy < 0)
            gy = 0;
        else if (m_0b64 <= gy)
            gy = m_0b64 - 1;
        flora->m_grid_x = gx;
        flora->m_grid_y = gy;
        flora->m_at_0c = 0;
        const Flora_kind &flora_kind = flora_kinds[kind];
        int variants = flora_kind.m_a0;
        flora->m_shade = shade;
        flora->m_rand = (variants * 30 + rand_seed) % variants;
        flora->m_frame = frame;
        flora->m_scale = scale;
        set.m_count = set.m_count + 1;
    }

    // Shade one entry of a placed-flora set for the shadow pass: lazily
    // allocate the set's array, then for every mesh/corner-range pair of the
    // entry tint the corners of the mesh's face-corner range by the shade
    // value. The shade is 1.0 for kinds flagged 0x08; otherwise it is the
    // viewer-relative up-axis dot product (gated on the terrain cell word)
    // possibly dimmed by 0.1 when the light-direction ray to the viewer is
    // blocked. In HLSL mode with config 0x8c set the ray check is skipped;
    // with config 0x8c == 2 the whole entry is skipped. A light direction
    // whose averaged z is at least 1.5 skips the ray check as well.
    // noinline: the target's build_shadows calls the out-of-line weak copy.
    // WBRE_EQUIV _ZN17Terrain_generator18shade_placed_floraER16Placed_flora_setib: identical statements, calls, offsets and float operation order (the ray-check call arguments were swapped: the target passes the 0.05x viewer point first, the 1000x point second - fixed); remaining diffs are scheduling only: GCC 5.4 keeps `this` in r12 and spills the `update` flag as a byte (the target keeps `update` in r12d and `this` on the stack, frame 0x58 vs 0x68), hoists the corner-range pointers and precomputes the last end slot, and allocates the corner tints in registers instead of reloading the camera/shade locals.
    __attribute__((noinline)) inline void shade_placed_flora(Placed_flora_set &set, int index, bool update)
    {
        if (set.m_data == 0)
            set.m_data = new Placed_flora[set.m_capacity];
        Placed_flora *flora = &set.m_data[index];
        if (rgl_HLSL_mode != 0 && rgl_config.m_at_0x8c == 2)
            return;
        int pairs = flora->m_pad_b0;
        if (pairs <= 0)
            return;
        const Flora_kind &kind = flora_kinds[flora->m_kind];
        // The pair fields are interleaved in the entry: mesh pointers at
        // 0x70 (8-byte stride), corner-range starts at 0x90 and ends at
        // 0xa0 (4-byte strides).
        rglMesh **meshes = reinterpret_cast<rglMesh **>(reinterpret_cast<char *>(flora) + 0x70);
        int *corner_starts = reinterpret_cast<int *>(reinterpret_cast<char *>(flora) + 0x90);
        int *corner_ends = reinterpret_cast<int *>(reinterpret_cast<char *>(flora) + 0xa0);
        for (int i = 0; i < pairs; ++i)
        {
            rglMesh *mesh = meshes[i];
            if ((mesh->material->flags & 0x40) == 0)
                continue;
            float shade = 1.0f;
            if (kind.flag_9a & 0x08)
            {
                rglTerrain_map *terrain = m_scene->m_terrain_map;
                char *row = *(char **)(terrain->m_data + (long long)flora->m_grid_x * 8);
                int cell_word = *(int *)(row + (long long)flora->m_grid_y * 0x10 + 8 + flora->m_at_0c * 4);
                if (cell_word >= 0)
                {
                    const rglVec3 &up = flora->m_frame.rot_u;
                    float v = -m_f9322c.y * up.y - m_f9322c.x * up.x - m_f9322c.z * up.z;
                    shade = 0.0f > v ? 0.0f : v;
                }
            }
            if (rgl_HLSL_mode == 0 || rgl_config.m_at_0x8c == 0)
            {
                const Flora_kind_slot &slot = kind.m_b0[flora->m_rand];
                float lx = (slot.dir_a.x + slot.dir_b.x) * 0.5f;
                float ly = (slot.dir_a.y + slot.dir_b.y) * 0.5f;
                float lz = (slot.dir_a.z + slot.dir_b.z) * 0.5f;
                if (lz < 1.5f)
                {
                    if (lz < 0.3f)
                    {
                        lx += flora->m_frame.o.x;
                        ly += flora->m_frame.o.y;
                        lz = 0.3f + flora->m_frame.o.z;
                    }
                    else
                    {
                        lx += flora->m_frame.o.x;
                        ly += flora->m_frame.o.y;
                        lz += flora->m_frame.o.z;
                    }
                    rglVec3 a;
                    rglVec3 b;
                    a.x = lx - m_f9322c.x * 1000.0f;
                    a.y = ly - m_f9322c.y * 1000.0f;
                    a.z = lz - m_f9322c.z * 1000.0f;
                    b.x = lx - m_f9322c.x * 0.05f;
                    b.y = ly - m_f9322c.y * 0.05f;
                    b.z = lz - m_f9322c.z * 0.05f;
                    bool visible;
                    if (update)
                        visible = m_scene->check_point_can_see_point(b, a, 50.0f, 0) != 0;
                    else
                        visible = m_scene->m_terrain_map->check_point_can_see_point(b, a);
                    if (!visible)
                        shade *= 0.1f;
                }
            }
            rglCorner *corners = mesh->face_corners.data();
            int start = corner_starts[i];
            int end = corner_ends[i];
            if (start < end)
            {
                float red = 1.5f * m_f93254 + shade * m_f93274;
                float green = 1.5f * m_f93250 + shade * m_f93270;
                float blue = 1.5f * m_f9324c + shade * m_f9326c;
                for (rglCorner *c = corners + start; c != corners + end; ++c)
                {
                    unsigned int src = c->u2;
                    int r = (int)((float)(src & 0xff) / 255.0f * red * 256.0f);
                    int g = (int)((float)((src >> 8) & 0xff) / 255.0f * green * 256.0f);
                    int b = (int)((float)((src >> 16) & 0xff) / 255.0f * blue * 256.0f);
                    c->u0 = ((unsigned)r >= 0xffu ? 0xffu : (unsigned)r) |
                            ((unsigned)g > 0xfeu ? 0xff00u : ((unsigned)g << 8)) |
                            ((unsigned)b > 0xfeu ? 0xffff0000u : (((unsigned)b << 16) | 0xff000000u));
                }
            }
            mesh->f_2cc = true;
        }
    }

    // WBRE_EQUIV _ZN17Terrain_generator15get_fauna_matchERKiS1_S1_: GCC lays out the
    // category==2/3 blocks and the first fauna test differently (target outlines the
    // category==3 block and duplicates the fauna==2 test there)
    float get_fauna_match(const int &flora_kind, const int &fauna_kind, const int &category)
    {
        const Flora_kind &kind = flora_kinds[flora_kind];
        if (category == 0)
        {
            if (!(kind.flag_9a & 0x40))
                return 0.0f;
        }
        else if (category == 1)
        {
            if (kind.flags & 0x480000)
                return 0.0f;
        }
        else if (category == 2)
        {
            if (!(kind.flag_9a & 0x08))
                return 0.0f;
        }
        else if (category == 3)
        {
            if (!(kind.flag_9b & 0x02))
                return 0.0f;
        }
        if (fauna_kind == 2 && !(kind.flag_98 & 0x08))
            return 0.0f;
        if (fauna_kind == 10 && !(kind.flag_99 & 0x08))
            return 0.0f;
        if (fauna_kind == 4 && !(kind.flag_98 & 0x10))
            return 0.0f;
        if (fauna_kind == 12 && !(kind.flag_99 & 0x10))
            return 0.0f;
        if (fauna_kind == 5 && !(kind.flag_98 & 0x20))
            return 0.0f;
        if (fauna_kind == 13 && !(kind.flag_99 & 0x20))
            return 0.0f;
        if (fauna_kind == 3 && !(kind.flag_98 & 0x04))
            return 0.0f;
        if (fauna_kind == 11 && !(kind.flag_99 & 0x04))
            return 0.0f;
        if ((fauna_kind & 7) == 7 && !(kind.flag_98 & 0x04))
            return 0.0f;
        return 1.0f;
    }

    // The target calls rglBody::create_entity_body_instance out of line; without the
    // noinline on that definition GCC folds its whole body in here.
    // WBRE_EQUIV _ZN17Terrain_generator16add_flora_bodiesER16Placed_flora_setRKb: identical statements, virtual
    // calls, offsets and memory effects; only the element/kind pointers swap between
    // rbx/rbp, the loop-bottom test inverts (cmp i,count/jge vs cmp count,i/jle), and
    // the add_flags block orders its two argument setups differently.
    inline void add_flora_bodies(Placed_flora_set &set, const bool &shade)
    {
        for (int i = 0; i < set.m_count; ++i)
        {
            if (set.m_data == 0)
                set.m_data = new Placed_flora[set.m_capacity];
            Placed_flora *flora = &set.m_data[i];
            Flora_kind &kind = flora_kinds[flora->m_kind];
            int rand = flora->m_rand % kind.m_a0;
            flora->m_rand = rand;
            rglBody *body =
                *reinterpret_cast<rglBody **>(reinterpret_cast<char *>(kind.m_b0) + (long)rand * 0xd0 + 0xa0);
            if (shade && body != 0)
            {
                rglBody_part *part = body->create_entity_body_instance();
                part->scale_body(flora->m_scale);
                part->set_frame(flora->m_frame);
                if ((kind.flag_9a & 0x20) == 0)
                {
                    bool update = false;
                    int flags = 0x200;
                    part->add_flags(flags, update);
                }
                bool flag = true;
                if (rgl_config.edit_mode == 0 && rgl_disable_moveable_flag_optimization == 0)
                    flag = (part->flags & 0x840000) != 0;
                m_scene->add_body(part, flora->m_frame, flag);
            }
        }
    }
    // Parse up to six big-endian 32-bit words out of a hex key string,
    // taking eight characters at a time from the end of the string.
    // WBRE_EQUIV _ZN17Terrain_generator7set_keyERK9rglString: GCC assigns the key [demoted: flaky insufficient coverage 1/26]
    // reference to r15 instead of rbx and spills the running position at a
    // different stack slot (frame 0x158 vs 0x168); same logic and block layout.
    inline void set_key(const rglString &key)
    {
        m_keys[0] = 0;
        m_keys[1] = 0;
        m_keys[2] = 0;
        m_keys[3] = 0;
        m_keys[4] = 0;
        m_keys[5] = 0;
        int pos = key.get_length();
        rglString sub;
        int start = 0;
        if (key[0] == '0' && (key[1] == 'x' || key[1] == 'X'))
            start = 2;
        int n = 0;
        while (start < pos && n <= 5)
        {
            int begin = pos - 8;
            if (start > begin)
                begin = start;
            sub = key.get_substring(begin, pos);
            int value = 0;
            for (int i = 0; i < sub.get_length(); ++i)
            {
                char c = sub[i];
                if (c >= '0' && c <= '9')
                    value = value * 16 + (c - '0');
                else if (c >= 'a' && c <= 'f')
                    value = value * 16 + (c - 'a' + 10);
                else if (c >= 'A' && c <= 'F')
                    value = value * 16 + (c - 'A' + 10);
                else
                    value *= 16;
            }
            m_keys[n] = value;
            ++n;
            pos -= 8;
        }
    }

    // Pick the flora set matching the kind's placement flags and place it.
    // The call is repeated per branch; GCC's tail merging folds it back into a
    // single shared block (the target has one call and no return value).
    inline void place_extra_flora(int kind, const rglMatrix_frame &frame, const rglVec3 &scale, int rand_seed,
                                  bool shade)
    {
        unsigned long long flags = flora_kinds[kind].flags;
        if (flags & 0x80000)
        {
            place_extra_flora_to_set(*reinterpret_cast<Placed_flora_set *>(&m_f929e8), kind, frame, scale,
                                     rand_seed, shade);
            return;
        }
        if (flags & 0x400000)
        {
            place_extra_flora_to_set(*reinterpret_cast<Placed_flora_set *>(&m_f925d0), kind, frame, scale,
                                     rand_seed, shade);
            return;
        }
        if (flags & 0x2000000)
        {
            place_extra_flora_to_set(*reinterpret_cast<Placed_flora_set *>(&m_f92e00), kind, frame, scale,
                                     rand_seed, shade);
            return;
        }
        place_extra_flora_to_set(*reinterpret_cast<Placed_flora_set *>(&m_f921b8), kind, frame, scale,
                                 rand_seed, shade);
    }

    // Shade the placed-flora sets for the shadow pass (HLSL mode with realistic
    // plant shadows): lazily allocate each set's array and shade every entry.
    // In non-HLSL mode with environment shadows on, assign the shadow map's
    // material to every entity of the shadow grid instead. `entities` is unused.
    // WBRE_WIP _ZN17Terrain_generator13build_shadowsERSt6vectorIP19rglStrategic_entitySaIS2_EE: identical statements, calls, offsets and memory effects; GCC 5.4 keeps the shadow-grid row/column counts in registers instead of reloading them per iteration (the target reloads; the grid stores cannot alias the counts in the real game), rotates the HLSL flora-set loop blocks, and the local static helper orders its two argument moves differently (same call sequence, same 0x18-byte queue entry). [demoted seed=0xdb8525c7f1a21453: run #68 (m4:0x30f925e0=-1): call #6 differs: target=__cxa_throw_bad_array_new_length(('__unk__', frozenset({0}), (345918]
    inline void build_shadows(std::vector<rglStrategic_entity *> &entities)
    {
        if (rgl_HLSL_mode == 0)
        {
            if (rgl_config.m_at_0x30 == 0)
                return;
            terrain_generator_wait_directx();
            if (m_fb72b4 <= 0)
                return;
            // The shadow map's first member (its render-target material); read
            // through a void* because the member is private to rglRender_context.
            void *shadow_material = *reinterpret_cast<void **>(&rgl_shadow_map);
            void **grid = reinterpret_cast<void **>(reinterpret_cast<char *>(this) + 0xfb7390);
            for (int i = 0; i < m_fb72b4; ++i)
            {
                for (int j = 0; j < m_fb72b8; ++j)
                {
                    void *entity = grid[i * 5 + j];
                    if (entity != 0)
                        *reinterpret_cast<void **>(reinterpret_cast<char *>(entity) + 0x150) =
                            shadow_material;
                }
            }
        }
        else
        {
            terrain_generator_wait_directx();
            if (rgl_config.m_at_0x8c != 1 || rgl_HLSL_mode == 0)
                return;
            Placed_flora_set *set = reinterpret_cast<Placed_flora_set *>(&m_f921b8);
            for (int i = 0; i < set->m_count; ++i)
            {
                if (set->m_data == 0)
                    set->m_data = new Placed_flora[set->m_capacity];
                shade_placed_flora(*set, i, false);
            }
            set = reinterpret_cast<Placed_flora_set *>(&m_f925d0);
            for (int i = 0; i < set->m_count; ++i)
            {
                if (set->m_data == 0)
                    set->m_data = new Placed_flora[set->m_capacity];
                shade_placed_flora(*set, i, false);
            }
        }
    }

    int m_keys[6];                        // 0x00000
    Terrain_flora_slot m_18[15];          // 0x00018 flora name slots, ends 0xb58
    char pad_b58[0xb60 - 0xb58];          // 0x00b58
    int m_0b60;                           // 0x00b60 flora grid width
    int m_0b64;                           // 0x00b64 flora grid height
    char pad_b68[0xf921a8 - 0xb68];       // 0x00b68
    rglScene *m_scene;                    // 0xf921a8
    char pad_f921b0[0xf921b0 - 0xf921b0]; // 0xf921b0
    float m_0f921b0;                      // 0xf921b0 world-to-flora-grid scale divisor
    char pad_f921b4[0xf921b8 - 0xf921b4]; // 0xf921b4
    Terrain_counted_ptr m_f921b8;         // 0xf921b8
    char pad_f921c8[0xf925d0 - 0xf921c8]; // 0xf921c8
    Terrain_counted_ptr m_f925d0;         // 0xf925d0
    char pad_f925e0[0xf929e8 - 0xf925e0]; // 0xf925e0
    Terrain_counted_ptr m_f929e8;         // 0xf929e8
    char pad_f929f8[0xf92e00 - 0xf929f8]; // 0xf929f8
    Terrain_counted_ptr m_f92e00;         // 0xf92e00
    char pad_f92e10[0xf9322c - 0xf92e10]; // 0xf92e10
    rglVec3 m_f9322c;                     // 0xf9322c viewer position the flora shading rays are built around
    char pad_f9323c[0xf9324c - 0xf9323c]; // 0xf9323c
    float m_f9324c;                       // 0xf9324c blue shade base
    float m_f93250;                       // 0xf93250 green shade base
    float m_f93254;                       // 0xf93254 red shade base
    char pad_f93258[0xf9326c - 0xf93258]; // 0xf93258
    float m_f9326c;                       // 0xf9326c blue shade shade-term
    float m_f93270;                       // 0xf93270 green shade shade-term
    float m_f93274;                       // 0xf93274 red shade shade-term
    char pad_f93278[0xfb72b4 - 0xf93278]; // 0xf93278
    int m_fb72b4;                         // 0xfb72b4 shadow-grid row count
    int m_fb72b8;                         // 0xfb72b8 shadow-grid column count
    char pad_fb72bc[0xfb7390 - 0xfb72bc]; // 0xfb72bc
    void *m_fb7390;                       // 0xfb7390 shadow grid: entity pointers, 0x28-byte row stride
    char pad_fb7398[0xfb8768 - 0xfb7398]; // 0xfb7398
    rglString m_fb8768;                   // 0xfb8768
    char pad_fb8800[0xfb8848 - 0xfb8800]; // 0xfb8800
    Terrain_owned_ptr m_fb8848;           // 0xfb8848
    char pad_fb8850[0xfb8860 - 0xfb8850]; // 0xfb8850
    rglBody_part *m_fb8860;               // 0xfb8860 terrain collision body (transferred to Havok)
    std::vector<rglVec3> m_fb8868;        // 0xfb8868 MOPP collision-tree vertices
    std::vector<int> m_fb8880;            // 0xfb8880 MOPP collision-tree indices
};

#endif