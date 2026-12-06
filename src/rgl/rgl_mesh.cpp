// rglMesh out-of-line methods. See rgl_entity.h for the layout.

#include "rgl_entity.h"

#include "rgl_graphics_context.h"
#include "rgl_particle_system.h"
#include "rgl_render_context.h"
#include "rgl_resource_manager.h"

#include "../../include/rgl_window_manager.h"

extern rglResource_manager rgl_rm;

// One deform record (0x30 bytes): the mesh owns the two buffers it points at.
// The record array lives in a block whose first 8 bytes hold the record count.
struct rglMesh_deform_record
{
    void *f_0; // 0x00
    char pad_8[0x10];
    void *f_18; // 0x18
    char pad_20[0x10];
}; // 0x30

// Destroys the mesh. When the resource manager has already been reset (the
// game's final cleanup) everything the manager owns is left alone.
// WBRE_EQUIV _ZN7rglMeshD1Ev: identical control flow, field offsets, call sequence and free order (material refcount, particle systems, attached light, buffer ids, deform record block, then the members in reverse declaration order and the base); only codegen differs -- GCC 5.4 keeps the particle-system loop's size in a register instead of recomputing v_238.size() after each operator delete, keeps the deform-record end pointer in a register instead of re-reading deform.handle, and lays the reset path out as one shared block where the target duplicates the deform and vertex-group loops (635 vs 857 bytes)
// WBRE_EQUIV _ZN7rglMeshD2Ev: same body as D1 (alias at the same address in the target), same codegen differences
rglMesh::~rglMesh()
{
    if (!rgl_rm.m_at_0x608)
    {
        if (material)
            material->f_1a0--;

        for (size_t i = 0; i < v_238.size(); ++i)
        {
            rglParticle_system *ps = v_238[i];
            if (ps)
            {
                if (ps->m_data)
                    delete ps->m_data;
                delete ps;
            }
        }

        if (f_250)
        {
            delete f_250;
            f_250 = 0;
        }

        if (f_388)
        {
            delete[] (char *)f_388;
            f_388 = 0;
        }

        if (f_2d0)
        {
            rgl_gc.delete_buffers(f_2d0);
            f_2d0 = 0;
            f_2cc = true;
        }
        if (f_2f4)
        {
            rgl_gc.delete_buffers(f_2f4);
            f_2f4 = 0;
            f_2ec = true;
        }
    }

    if (deform.handle)
    {
        char *block = (char *)deform.handle - 8;
        size_t count = *(size_t *)block;
        rglMesh_deform_record *records = (rglMesh_deform_record *)deform.handle;
        rglMesh_deform_record *it = records + count;
        while (it != records)
        {
            --it;
            if (it->f_18)
                delete (char *)it->f_18;
            if (it->f_0)
                delete (char *)it->f_0;
        }
        delete[] block;
    }
    if (deform.data)
        delete[] (char *)deform.data;
}

// Static helpers (same TU, not matched individually).
static void check_deform_impl(rglMesh *m);

// WBRE_EQUIV _ZN7rglMesh21tick_particle_systemsEP9rglEntityRKfRK15rglMatrix_frame: same 4x4 frame
// product (12 real lanes plus the origin row's translation), same tick call and same grow-the-entity-
// radius test/`set_radius(r, true)`; only codegen differs -- the target spills the 32 inputs into a
// 0x40-byte frame that it copies to the call argument and keeps the accumulator pairs packed in
// rbp/rbx/r12/r13, and it speculatively devirtualises radius()/set_radius() (address test plus an
// out-of-line indirect-call block, 1239 vs 971 bytes)
// Ticks every particle system attached to the mesh: each system is advanced by
// dt in the mesh's placement frame (f_278 composed with the given frame), and
// the entity's bounding radius is grown to the system's own radius.
void rglMesh::tick_particle_systems(rglEntity *entity, float const &dt, rglMatrix_frame const &frame)
{
    const rglMatrix_frame &local = f_278;
    for (std::vector<rglParticle_system *>::iterator it = v_238.begin(); it != v_238.end(); ++it)
    {
        rglParticle_system *ps = *it;

        rglMatrix_frame world;
        world.rot_s.x =
            local.rot_s.x * frame.rot_s.x + local.rot_s.y * frame.rot_f.x + local.rot_s.z * frame.rot_u.x;
        world.rot_s.y =
            local.rot_s.x * frame.rot_s.y + local.rot_s.y * frame.rot_f.y + local.rot_s.z * frame.rot_u.y;
        world.rot_s.z =
            local.rot_s.x * frame.rot_s.z + local.rot_s.y * frame.rot_f.z + local.rot_s.z * frame.rot_u.z;
        world.rot_f.x =
            local.rot_f.x * frame.rot_s.x + local.rot_f.y * frame.rot_f.x + local.rot_f.z * frame.rot_u.x;
        world.rot_f.y =
            local.rot_f.x * frame.rot_s.y + local.rot_f.y * frame.rot_f.y + local.rot_f.z * frame.rot_u.y;
        world.rot_f.z =
            local.rot_f.x * frame.rot_s.z + local.rot_f.y * frame.rot_f.z + local.rot_f.z * frame.rot_u.z;
        world.rot_u.x =
            local.rot_u.x * frame.rot_s.x + local.rot_u.y * frame.rot_f.x + local.rot_u.z * frame.rot_u.x;
        world.rot_u.y =
            local.rot_u.x * frame.rot_s.y + local.rot_u.y * frame.rot_f.y + local.rot_u.z * frame.rot_u.y;
        world.rot_u.z =
            local.rot_u.x * frame.rot_s.z + local.rot_u.y * frame.rot_f.z + local.rot_u.z * frame.rot_u.z;
        world.o.x =
            local.o.x * frame.rot_s.x + local.o.y * frame.rot_f.x + local.o.z * frame.rot_u.x + frame.o.x;
        world.o.y =
            local.o.x * frame.rot_s.y + local.o.y * frame.rot_f.y + local.o.z * frame.rot_u.y + frame.o.y;
        world.o.z =
            local.o.x * frame.rot_s.z + local.o.y * frame.rot_f.z + local.o.z * frame.rot_u.z + frame.o.z;

        ps->tick(dt, world);

        const float *radius = entity->radius();
        if (*radius < ps->f_0x1c0)
            entity->set_radius(ps->f_0x1c0, true);
    }
}

// The heavy mesh-drawing body render() delegates to: a large static in the
// original, reconstructed separately. Left undefined here so render() keeps its
// real call site; the comparator treats the (unnamed-in-target) call target as
// an assumption.
extern void wbre_mesh_render_body(rglMesh *mesh, rglRender_context *ctx, rglMatrix_frame const &frame);

// Verified 2024: the equiv harness maps only the target function's own pages, so its call into the
// unnamed 945B ensure_local helper (0xe0d230 / 0xecdf90, two static copies) always traps and has no
// effect, while any body we provide executes (and the runner then even steps into the vector
// operator= targets it calls) -- the two can therefore only ever MATCH byte-for-byte, never be
// verified as EQUIV, until that helper is reconstructed and its own copies matched.
// WBRE_WIP _ZN7rglMesh15rescale_mesh_2dERK7rglVec2S2_: the bounding-box rescale below is the target's operation for operation (same min 9999 / max 0 seeds, same zero-extent bail, same per-vertex rescale and b = a copy; only GCC's register/scheduling choices differ), but the leading ensure_local() call has no reconstructable body yet (945B static deform-copy helper) so the equiv runner cannot resolve the relocation.
// Rescales the mesh's 2D bounding box onto the rectangle [a, b]: each vertex is
// shifted by the box's lower corner, scaled by the axis ratios (the z axis by
// their average) and moved back to a.
void rglMesh::rescale_mesh_2d(const rglVec2 &a, const rglVec2 &b)
{
    if (!has_own_faces)
        ensure_local();

    float min_x = 9999.0f;
    float max_x = 0.0f;
    float min_y = 9999.0f;
    float max_y = 0.0f;
    std::vector<rglMesh_vertex> const &src = mesh_vertices;
    for (std::vector<rglMesh_vertex>::const_iterator it = src.begin(); it != src.end(); ++it)
    {
        if (it->a.x < min_x)
            min_x = it->a.x;
        if (it->a.x > max_x)
            max_x = it->a.x;
        if (it->a.y < min_y)
            min_y = it->a.y;
        if (it->a.y > max_y)
            max_y = it->a.y;
    }
    if (max_x - min_x == 0.0f || max_y - min_y == 0.0f)
        return;

    float scale_x = (b.x - a.x) / (max_x - min_x);
    float scale_y = (b.y - a.y) / (max_y - min_y);
    float scale_z = (scale_x + scale_y) * 0.5f;

    std::vector<rglMesh_vertex> &dst = mesh_vertices;
    for (std::vector<rglMesh_vertex>::iterator it = dst.begin(); it != dst.end(); ++it)
    {
        it->a.x = (it->a.x - min_x) * scale_x + a.x;
        it->a.y = (it->a.y - min_y) * scale_y + a.y;
        it->a.z = it->a.z * scale_z;
        it->b = it->a;
    }
    f_2cc = true;
}

void rglMesh::set_base_mesh(rglMesh *m)
{
    base_mesh = m;
}

void rglMesh::set_mesh_render_state() const
{
    rglAlpha_blend_mode mode;
    if (f_160)
        mode = rglAlpha_blend_normal;
    else if ((material->flags & 0x700) == 0x700)
        mode = (color & 0xff000000) != 0xff000000 ? rglAlpha_blend_normal : rglAlpha_blend_opaque;
    else
        mode = (rglAlpha_blend_mode)((material->flags & 0x700) >> 8);
    rgl_gc.set_alpha_blend_mode(mode);
}

void rglMesh::check_deform_to_time()
{
    if (deform_time_b == deform_time_a)
        return;
    check_deform_impl(this);
}

int rglMesh::render(rglRender_context *ctx, rglMatrix_frame const &frame)
{
    if (__builtin_expect(ctx->m_at_0x244 & render_flags, 1) == 0)
        return 0;
    wbre_mesh_render_body(this, ctx, frame);
    return 0;
}

void rglMesh::clear_with_swap()
{
    std::vector<rglCorner> a;
    std::vector<rglCorner_skin_data> b;
    std::vector<rglMesh_vertex> c;
    std::vector<rglVertex_group> d;
    std::vector<rglMesh_face> e;
    b.swap(corner_skin);
    c.swap(mesh_vertices);
    e.swap(deform_weights);
    a.swap(face_corners);
    d.swap(vertex_groups);
}

// WBRE_EQUIV _ZN7rglMesh14add_pixel_lineERKiRK7rglVec2RKfS6_S6_RKj: same pixel-snapped line endpoints and scale; GCC hoists the shared p1.z zero-init above the axis test and schedules the vec3 field stores differently (346 vs 332 bytes)
void rglMesh::add_pixel_line(const int &orientation, const rglVec2 &pos, const float &offset,
                             const float &start, const float &end, const unsigned int &color)
{
    rglVec3 p0;
    rglVec3 p1;
    float scale;
    if (orientation == 1)
    {
        p1.z = 0.0f;
        float dim = (float)rgl_window_manager.m_c38;
        scale = 1.0f / dim;
        float fixed = (float)(int)((pos.x + offset) * dim) / dim - pos.x;
        p1.x = fixed;
        p0.x = fixed;
        p1.y = end;
        p0.y = start;
        p0.z = 0.0f;
    }
    else if (orientation != 0)
    {
        p1.z = 0.0f;
        float dim = (float)rgl_window_manager.m_c38;
        scale = 1.0f / dim;
        float fixed = (float)(int)((pos.y + offset) * dim) / dim - pos.y;
        p1.x = end;
        p0.x = start;
        p1.y = fixed;
        p0.y = fixed;
        p0.z = 0.0f;
    }
    else
    {
        p1.z = 0.0f;
        float dim = (float)rgl_window_manager.m_client_height;
        scale = 1.0f / dim;
        float fixed = (float)(int)((pos.y + offset) * dim) / dim - pos.y;
        p1.x = end;
        p0.x = start;
        p1.y = fixed;
        p0.y = fixed;
        p0.z = 0.0f;
    }
    add_line(p0, p1, color, scale);
}

int rglMesh::get_unique_allocated_size()
{
    int size = 0;
    if (has_own_vertices)
        size = int((char *)&*deform_weights.end() - (char *)&*deform_weights.begin());
    if (has_own_faces)
    {
        char *first = (char *)&*vertex_groups.begin();
        char *last = (char *)&*vertex_groups.end();
        long group_bytes = last - first;
        size += int((char *)&*corner_skin.end() - (char *)&*corner_skin.begin()) +
                int((char *)&*mesh_vertices.end() - (char *)&*mesh_vertices.begin()) +
                int((char *)&*face_corners.end() - (char *)&*face_corners.begin()) + int(group_bytes);
        if ((group_bytes >> 5) != 0)
        {
            rglVertex_group *g = &*vertex_groups.begin();
            do
            {
                size += int(g->f_10 - g->ptr);
                g++;
            } while ((char *)g != last);
        }
    }
    return size;
}

// WBRE_WIP _ZN7rglMesh25remove_unused_vertex_dataEv: same swap-last-into-unused-slot algorithm (re-test the same index after a removal), the same guarded face renumber and the same two resize(size()-1) calls; GCC 5.4 inlines vector::_M_default_append's grow/fill path here while the target keeps the out-of-line calls (0xde14b0/0xde17b0) - same memory effects. [demoted seed=0x8d7dfc27dfddb6fe: run #32 (m8:0x300001b8=0): stop mismatch: target=fault:0x0 vs ours=steps]
// Drops every vertex no face refers to, swapping the last vertex (and its
// corner) into the freed slot and renumbering the faces that pointed at it;
// returns how many were removed and flags the mesh for a rebuild.
// The removed slot keeps index i (the loop re-tests the same index); the
// target's dec/inc pair at +0x204/+0xca nets zero, so no decrement here.
int rglMesh::remove_unused_vertex_data()
{
    int removed = 0;

    for (int i = 0; i < mesh_vertices.size();)
    {
        bool used = false;
        for (std::vector<rglMesh_face>::const_iterator it = deform_weights.begin();
             it != deform_weights.end(); ++it)
        {
            if (it->a == i || it->b == i || it->c == i)
            {
                used = true;
                break;
            }
        }

        if (used)
        {
            ++i;
            continue;
        }

        std::size_t n = mesh_vertices.size();
        int last = (int)(n - 1);
        mesh_vertices[i] = mesh_vertices[last];
        face_corners[i] = face_corners[last];
        face_corners[i].s = (short)i;
        for (std::vector<rglMesh_face>::iterator it = deform_weights.begin(); it != deform_weights.end();
             ++it)
        {
            if (it->a == last)
                it->a = (unsigned short)i;
            if (it->b == last)
                it->b = (unsigned short)i;
            if (it->c == last)
                it->c = (unsigned short)i;
        }

        mesh_vertices.resize(n - 1);
        face_corners.resize(face_corners.size() - 1);

        ++removed;
    }

    if (removed)
    {
        f_2cc = true;
        f_2ec = true;
    }

    return removed;
}
