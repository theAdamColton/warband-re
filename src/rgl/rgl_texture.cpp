// Reconstructed rglTexture method bodies. Members and offsets come from the
// pinned layout in rgl_texture.h; handle accessors and the on-demand flag
// calculation are pinned by the target code.

#include "rgl_texture.h"
#include "rgl_gl_common.h"
#include "rgl_graphics_context.h"

unsigned int rglTexture::get_cube_handle()
{
    return m_cube;
}

unsigned int rglTexture::get_depth_stencil_handle()
{
    return m_depth_stencil;
}

unsigned int rglTexture::get_top_surface()
{
    return (m_level == 1) ? m_surface : m_depth_stencil;
}

void rglTexture::is_ondemand_texture_calc()
{
    unsigned int flags = m_flags & 0xf000000;
    bool use_ondemand = rgl_config.use_ondemand_textures();
    if (flags)
    {
        m_flags &= ~0x10000000;
        return;
    }
    if (!use_ondemand)
    {
        m_flags &= ~0x10000000;
        return;
    }
    if ((m_flags & 3) == 0 && (m_flags & 0x80) == 0)
    {
        m_flags |= 0x10000000;
    }
    else
    {
        m_flags &= ~0x10000000;
    }
}

void rglTexture::delete_full()
{
    rgl_gc.delete_textures(m_cur_handle);
    m_type = 0;
}
