// rglMesh out-of-line methods. See rgl_entity.h for the layout.

#include "rgl_entity.h"

#include "rgl_graphics_context.h"
#include "rgl_render_context.h"

#include "../../include/rgl_window_manager.h"

// WBRE_WIP _ZN7rglMeshD1Ev: 857B complex destructor (frees vectors, deletes lights/buffers, destroys rglString members)
// WBRE_WIP _ZN7rglMeshD2Ev: same as D1

// Static helpers (same TU, not matched individually).
static void check_deform_impl(rglMesh *m);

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

rglMesh::~rglMesh() {}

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

// WBRE_EQUIV _ZN7rglMesh25remove_unused_vertex_dataEv: same swap-last-into-unused-slot algorithm and the same two resize(size()-1) calls, but GCC 5.4 inlines vector::_M_default_append's grow/fill path here while the target keeps the out-of-line calls (0xde14b0/0xde17b0) - same memory effects.
// Drops every vertex no face refers to, swapping the last vertex (and its
// corner) into the freed slot and renumbering the faces that pointed at it;
// returns how many were removed and flags the mesh for a rebuild.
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
        --i;
    }

    if (removed)
    {
        f_2cc = true;
        f_2ec = true;
    }

    return removed;
}
