// Reconstructed rglTexture method bodies. Members and offsets come from the
// pinned layout in rgl_texture.h; handle accessors and the on-demand flag
// calculation are pinned by the target code.

#include <utility>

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

// WBRE_EQUIV _ZN10rglTexture15get_cur_handle0Ev: identical logic; codegen differs (GCC 5 preloads xor eax,eax and flips the m_loaded branch polarity, target jumps to the cold zero-return block)
unsigned int rglTexture::get_cur_handle0()
{
    if ((m_flags & 0x10000000) && m_type == 2)
        return m_cur_handle;
    if (m_loaded)
        return (unsigned int)m_handles[0];
    return 0;
}

unsigned int rglTexture::get_cur_handle(float t)
{
    if (m_loaded == 0)
        return 0;
    if (m_flags & 0x10000000)
    {
        if (m_type == 2)
        {
            m_0x100 = rgl_cur_msec[0];
            return m_cur_handle;
        }
        if (m_type == 0)
        {
            add_to_load_queue();
        }
        if (m_type < 2)
        {
            return m_handles[0];
        }
    }
    int index = 0;
    if (m_flags & 0xf000000)
    {
        index = (int)(t * (float)m_num_handles) % m_num_handles;
    }
    return m_handles[index];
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

void rglTexture::update(rglTexture const *other, int type, rglString const &name)
{
    directx_buffer_cs.leave(true);
    directx_cs.enter(true);
    directx_buffer_cs.enter(true);
    _delete_Imp();
    m_flags = other->m_flags;
    m_num_handles = other->m_num_handles;
    m_at_0xc0 = other->m_at_0xc0;
    m_at_0xc4 = other->m_at_0xc4;
    m_at_0xc8 = other->m_at_0xc8;
    m_at_0xcc = other->m_at_0xcc;
    m_at_0xd0 = other->m_at_0xd0;
    m_at_0xd4 = other->m_at_0xd4;
    init_Imp(type, name);
    directx_cs.leave(true);
}

void rglTexture::delete_full()
{
    rgl_gc.delete_textures(m_cur_handle);
    m_type = 0;
}

int rglTexture::_delete_Imp()
{
    if (m_loaded != 0)
    {
        if ((int)m_cube >= 0)
            rgl_gc.delete_textures(m_cube);
        if ((int)m_surface >= 0)
            rgl_gc.delete_textures(m_surface);
        if (m_handles && m_num_handles > 0)
        {
            for (int i = 0; i < m_num_handles; i++)
            {
                if ((int)m_handles[i] >= 0)
                    rgl_gc.delete_textures(m_handles[i]);
            }
        }
        if ((int)m_depth_stencil >= 0)
            rgl_gc.delete_render_buffers(m_depth_stencil);
        m_loaded = 0;
    }
    m_0x10c = 0;
    if (m_cur_handle != 0)
    {
        rgl_gc.delete_textures(m_cur_handle);
        m_type = 0;
    }
    if (m_handles)
    {
        delete[] m_handles;
        m_handles = 0;
    }
    m_num_handles = 0;
    return 0;
}

int rglTexture::init(int type, rglString const &name)
{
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
        call.code = 5;
        if (this)
            call.target = this;
        call.param = type;
        directx_calls.emplace_back(std::move(call));
    }
    return 0;
}

int rglTexture::restore()
{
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
        call.code = 6;
        if (this)
            call.target = this;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
    return 0;
}

extern unsigned long rgl_cur_msec[5];

int rglTexture::_delete()
{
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
        call.code = 7;
        if (this)
            call.target = this;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
    return 0;
}
