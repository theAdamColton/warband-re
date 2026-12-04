// Reconstructed rglRender_context::cleanup, kept in its own translation unit so
// the destructor emits an out-of-line call (the target does not inline it).

#include "rgl_render_context.h"

#include "rgl_gl_common.h"
#include "rgl_resource_manager.h"

void rglRender_context::cleanup()
{
    if (m_flag)
        return;

    if (rgl_get_thread_id() == main_thread_id)
        wait_directx_operations();

    if (m_rt_0x40 && __builtin_expect(!m_at_0x298, 0))
    {
        rgl_rm.return_render_target_texture(m_rt_0x40);
        m_rt_0x40 = 0;
    }
    if (__builtin_expect(m_at_0x68 && !m_at_0x298, 0))
        delete m_at_0x68;

    for (size_t i = 0; i < (size_t)(m_at_0x280 - m_at_0x278); i++)
        if (m_at_0x278[i])
            m_at_0x278[i]->on_frame_end();

    if (m_rt_0x00)
    {
        rgl_rm.return_render_target_texture(m_rt_0x00);
        if (m_rt_0x38 == m_rt_0x00)
            m_rt_0x38 = 0;
        m_rt_0x00 = 0;
    }
    if (m_rt_0x18)
    {
        rgl_rm.return_render_target_texture(m_rt_0x18);
        if (m_rt_0x38 == m_rt_0x18)
            m_rt_0x38 = 0;
        m_rt_0x18 = 0;
    }
    if (m_rt_0x10)
    {
        rgl_rm.return_depth_stencil_surface(m_rt_0x10);
        if (m_rt_0x48 == m_rt_0x10)
            m_rt_0x48 = 0;
        m_rt_0x10 = 0;
    }
    if (m_rt_0x08)
    {
        rgl_rm.return_render_target_texture(m_rt_0x08);
        m_rt_0x08 = 0;
    }
    if (m_rt_0x48)
    {
        rgl_rm.return_depth_stencil_surface(m_rt_0x48);
        m_rt_0x48 = 0;
    }
    if (m_at_0x78)
    {
        m_at_0x78->on_frame_end();
        m_at_0x78 = 0;
    }
}
