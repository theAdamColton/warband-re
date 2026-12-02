// rglRenderer member functions.

#include "rgl_renderer.h"
#include "rgl_gl_common.h"
#include "rgl_graphics_context.h"

void rglRenderer::draw_fullscreen_quad()
{
    glDisable(0xb44);
    __glewBindBuffer(0x8892, rgl_gc.m_at_0x108);
    glDrawArrays(7, 0, 4);
    glEnable(0xb44);
}

void rglRenderer_draw_postFX_node_cold(rglRenderer *self, const rglRender_context *ctx,
                                       rglRender_postFX_Node *node);

void rglRenderer::draw_postFX_node(const rglRender_context *ctx, rglRender_postFX_Node *node)
{
    if (node->m_at_0xc0 > 0)
        node->m_at_0xc0--;
    else
        rglRenderer_draw_postFX_node_cold(this, ctx, node);
}
