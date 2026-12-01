// Reconstructed rglTexture member functions (out-of-line). get_cur_handle0 and
// is_ondemand_texture_calc are declared-only (not yet byte-matched; see
// /tmp/wbre_majordomo/rgl_graphics_remaining.txt).

#include "rgl_texture.h"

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
    return m_level == 1 ? m_surface : m_depth_stencil;
}

void rglTexture::delete_full()
{
    rgl_gc.delete_textures(m_cur_handle);
    m_type = 0;
}
