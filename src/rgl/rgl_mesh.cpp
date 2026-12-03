// rglMesh out-of-line methods. See rgl_entity.h for the layout.

#include "rgl_entity.h"

#include "rgl_render_context.h"

// WBRE_WIP _ZN7rglMeshD1Ev: 857B complex destructor (frees vectors, deletes lights/buffers, destroys rglString members)
// WBRE_WIP _ZN7rglMeshD2Ev: same as D1

// Static helpers (same TU, not matched individually).
static void check_deform_impl(rglMesh *m);

void rglMesh::set_base_mesh(rglMesh *m)
{
    base_mesh = m;
}

rglMesh::~rglMesh() {}

void rglMesh::check_deform_to_time()
{
    if (deform_time_b == deform_time_a)
        return;
    check_deform_impl(this);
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
