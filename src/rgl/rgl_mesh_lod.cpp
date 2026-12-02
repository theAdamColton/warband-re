// rglMesh_lod out-of-line methods.

#include "rgl_mesh_lod.h"

#include "rgl_render_context.h"

static void render_mesh_impl(rglMesh *m, rglRender_context *ctx, rglMatrix_frame const &frame);

void rglMesh_lod::render(rglRender_context *ctx, rglMatrix_frame const &frame)
{
    for (std::vector<rglMesh *>::iterator p = meshes.begin(); p < meshes.end(); p++)
    {
        rglMesh *m = *p;
        if (m && (ctx->m_at_0x244 & m->render_flags))
            render_mesh_impl(m, ctx, frame);
    }
}
