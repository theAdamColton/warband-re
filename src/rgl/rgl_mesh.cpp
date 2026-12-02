// rglMesh out-of-line methods. See rgl_entity.h for the layout.

#include "rgl_entity.h"

#include "rgl_render_context.h"

// WBRE_WIP _ZN7rglMeshD0Ev: inlines D1 into D0 (29 vs 18B) until full D1 is implemented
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
