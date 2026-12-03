// rglRenderer member functions.

#include "rgl_renderer.h"
#include "rgl_gl_common.h"
#include "rgl_graphics_context.h"

#include <utility>

extern int rgl_HLSL_mode;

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

void rglRenderer::return_postFX_nodes_rt()
{
    if (m_cfa0)
    {
        rgl_rm.return_render_target_texture(m_cfa0);
        m_cfa0 = 0;
    }
    if (m_cad0)
    {
        rgl_rm.return_render_target_texture(m_cad0);
        m_cad0 = 0;
    }
    if (m_cb98)
    {
        rgl_rm.return_render_target_texture(m_cb98);
        m_cb98 = 0;
    }
    if (m_cc60)
    {
        rgl_rm.return_render_target_texture(m_cc60);
        m_cc60 = 0;
    }
    if (m_cd28)
    {
        rgl_rm.return_render_target_texture(m_cd28);
        m_cd28 = 0;
    }
    if (m_cdf0)
    {
        rgl_rm.return_render_target_texture(m_cdf0);
        m_cdf0 = 0;
    }
    if (m_ceb8)
    {
        rgl_rm.return_render_target_texture(m_ceb8);
        m_ceb8 = 0;
    }
    if (m_d068)
    {
        rgl_rm.return_render_target_texture(m_d068);
        m_d068 = 0;
    }
    if (m_d130)
    {
        rgl_rm.return_render_target_texture(m_d130);
        m_d130 = 0;
    }
    if (m_d1f8)
    {
        rgl_rm.return_render_target_texture(m_d1f8);
        m_d1f8 = 0;
    }
    if (m_d2c0)
    {
        rgl_rm.return_render_target_texture(m_d2c0);
        m_d2c0 = 0;
    }
    if (m_d388)
    {
        rgl_rm.return_render_target_texture(m_d388);
        m_d388 = 0;
    }
}

void rglRenderer::restore_hardcoded_fxs()
{
    if (rgl_HLSL_mode == 0)
        return;
    using_call_vectors_cs.enter(true);
    struct guard
    {
        ~guard()
        {
            using_call_vectors_cs.leave(true);
        }
    } g;
    {
        directx_thread_call call;
        call.code = 9;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
}
