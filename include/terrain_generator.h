// Terrain_generator: the scene's terrain object. Reconstructed destructor;
// members listed at their absolute offsets (the object is ~16 MB).

#ifndef WBRE_TERRAIN_GENERATOR_H
#define WBRE_TERRAIN_GENERATOR_H

#include <cstddef>

#include "../src/rgl/rgl_body.h"
#include "../src/rgl/rgl_body_part.h"
#include "../src/rgl/rgl_entity.h"
#include "../src/rgl/rgl_gl_common.h"
#include "../src/rgl/rgl_mesh_lod.h"
#include "../src/rgl/rgl_scene.h"
#include "../src/rgl/rgl_string.h"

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
// mesh, the source body and (optionally) its collision shape.
struct Flora_kind_slot
{
    rglString name;            // 0x000
    rglMeta_mesh *m_meta_mesh; // 0x098
    rglBody *m_body;           // 0x0a0
    rglBody_part *m_body_part; // 0x0a8
    char pad_b0[0xd0 - 0xb0];  // 0x0b0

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
    char pad_68[0xb0 - 0x68]; // 0x68
    int m_pad_b0;             // 0xb0 zeroed on placement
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

    void transfer_to_havok(); // defined elsewhere; declared for callers

    // Place one extra flora instance of `kind` at the end of `set`'s lazily
    // allocated array, converting the world-space origin to flora grid
    // coordinates clamped to the grid dimensions.
    // WBRE_WIP _ZN17Terrain_generator24place_extra_flora_to_setER16Placed_flora_setiRK15rglMatrix_frameRK7rglVec3ib: identical semantics (verified through place_extra_flora's EQUIV fuzz); GCC 5.4 assigns count/capacity to the opposite callee-saved registers, inverts the entry branch, hoists the shade load and lays out the float-conversion blocks differently (498B vs 501B).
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

    // WBRE_WIP _ZN17Terrain_generator16add_flora_bodiesER16Placed_flora_setRKb: GCC assigns the base and element pointers to the opposite callee-saved registers (rbx/rbp) and lays out the lazy-array allocation tail differently; semantics identical. [demoted seed=0xd6ef43f488de379f: run #81 (m1:0x30200000=1): stop mismatch: target=fault:0x1acdca04637d2 vs ours=fault_fetch:0x41200000]
    void add_flora_bodies(Placed_flora_set &set, const bool &shade)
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
    // WBRE_WIP _ZN17Terrain_generator7set_keyERK9rglString: GCC assigns the key [demoted: flaky insufficient coverage 1/26]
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

    // Pick the flora set matching the kind's placement flags and place it;
    // returns the shade flag.
    // WBRE_EQUIV _ZN17Terrain_generator17place_extra_floraEiRK15rglMatrix_frameRK7rglVec3ib: the target
    // returns shade by popping the pushed stack argument into rax; ours keeps it
    // in rbx and returns via mov eax,ebx after the same pop. The last flags
    // test encodes as cmovne here vs a jne to the call site there; frame 5B
    // larger. Return value and all memory effects identical.
    inline bool place_extra_flora(int kind, const rglMatrix_frame &frame, const rglVec3 &scale, int rand_seed,
                                  bool shade)
    {
        unsigned long long flags = flora_kinds[kind].flags;
        Placed_flora_set *set = reinterpret_cast<Placed_flora_set *>(&m_f929e8);
        if (flags & 0x80000)
            goto done;
        set = reinterpret_cast<Placed_flora_set *>(&m_f925d0);
        if (flags & 0x400000)
            goto done;
        set = reinterpret_cast<Placed_flora_set *>(&m_f92e00);
        if (flags & 0x2000000)
            goto done;
        set = reinterpret_cast<Placed_flora_set *>(&m_f921b8);
    done:
        place_extra_flora_to_set(*set, kind, frame, scale, rand_seed, shade);
        return shade;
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
    char pad_f92e10[0xfb8768 - 0xf92e10]; // 0xf92e10
    rglString m_fb8768;                   // 0xfb8768
    char pad_fb8800[0xfb8848 - 0xfb8800]; // 0xfb8800
    Terrain_owned_ptr m_fb8848;           // 0xfb8848
    char pad_fb8850[0xfb8868 - 0xfb8850]; // 0xfb8850
    Terrain_owned_ptr m_fb8868;           // 0xfb8868
    char pad_fb8870[0xfb8880 - 0xfb8870]; // 0xfb8870
    Terrain_owned_ptr m_fb8880;           // 0xfb8880
};

#endif