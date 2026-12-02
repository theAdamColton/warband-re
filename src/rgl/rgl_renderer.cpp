// rglRenderer member functions.

#include "rgl_renderer.h"

void rglRenderer_draw_postFX_node_cold(rglRenderer *self, const rglRender_context *ctx,
                                       rglRender_postFX_Node *node);

void rglRenderer::draw_postFX_node(const rglRender_context *ctx, rglRender_postFX_Node *node)
{
    if (node->m_at_0xc0 > 0)
        node->m_at_0xc0--;
    else
        rglRenderer_draw_postFX_node_cold(this, ctx, node);
}
