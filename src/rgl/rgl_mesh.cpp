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
    std::vector<rglMesh_deform> e;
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
