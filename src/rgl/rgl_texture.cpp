// Reconstructed rglTexture method bodies. Members and offsets come from the
// pinned layout in rgl_texture.h; handle accessors and the on-demand flag
// calculation are pinned by the target code.

#include <utility>

#include "rgl_texture.h"
#include "rgl_gl_common.h"
#include "rgl_graphics_context.h"
#include "rgl_io.h"
#include "rgl_music_track.h"
#include "rgl_resource_manager.h"

#include "../../include/language_manager.h"

// The target calls the engine's out-of-line rgl_snprintf directly.
int rgl_snprintf(char *buf, unsigned long size, const char *fmt, ...);

extern int rgl_HLSL_mode;

// Local definition matching the global module_ini_options; only the flag at
// 0x244 is needed by this TU.
struct Module_ini_options
{
    char pad_[0x244];
    int m_at_0x244; // 0x244 degraded-texture ini flag
};
extern Module_ini_options module_ini_options;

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

// WBRE_EQUIV _ZN10rglTexture8init_ImpEiRK9rglString: same degradation-level probe, handle allocation/memset, per-iteration path probes (base/HD/language/type-2), degraded-texture creation and the d3dx_create_texture_from_file calls; only branch layout, register allocation and cold-block placement of the early m_loaded/m_flags/m_level gates differ
int rglTexture::init_Imp(int type, rglString const &name)
{
    if (m_loaded != 0 || ((m_flags & 0x44) != 0 && rgl_HLSL_mode == 0))
        return 0;
    if (m_flags & 0x10)
        return 0;
    int result = 0;
    if (m_level == 0)
    {
        int degr = rglResource_manager::get_texture_degradation_level(m_at_0xb0);
        is_ondemand_texture_calc();
        unsigned int flags = m_flags;
        unsigned int lvl = (flags & 0x10000000) ? 7u : (unsigned int)degr;
        unsigned int num = (flags & 3) ? 0u : lvl;
        unsigned int flags_hi = flags & 0xf000000;
        if (flags_hi == 0)
        {
            m_num_handles = 1;
        }
        else
        {
            m_num_handles = (int)(flags_hi >> 22);
        }
        m_handles = new int[m_num_handles];
        memset(m_handles, 0, (size_t)m_num_handles * 4);
        if (m_num_handles > 0)
        {
            for (int i = 0; i < m_num_handles; i++)
            {
                char path[0x400];
                char hd_path[0x400];
                char plain_path[0x400];
                char lang_path[0x400];
                if (flags_hi == 0)
                {
                    rgl_snprintf(path, 0x400, "%sTextures/%s", get_base_path(), m_name.char_p());
                    rgl_snprintf(hd_path, 0x400, "%sTexturesHD/%s", get_base_path(), m_name.char_p());
                    rgl_snprintf(plain_path, 0x400, "%sTextures/%s", name.char_p(), m_name.char_p());
                    if ((m_flags & 8) != 0)
                    {
                        const char *module_name = m_name.char_p();
                        rglString language(language_manager.m_3ecf0);
                        rgl_snprintf(lang_path, 0x400, "%sTextures/languages/%s/%s", get_base_path(),
                                     language.char_p(), module_name);
                    }
                }
                else
                {
                    rgl_snprintf(path, 0x400, "%sTextures/%s_%d.dds", get_base_path(), m_name.char_p(), i);
                    rgl_snprintf(plain_path, 0x400, "%sTextures/%s_%d.dds", name.char_p(), m_name.char_p(),
                                 i);
                    if ((m_flags & 8) != 0)
                    {
                        const char *module_name = m_name.char_p();
                        rglString language(language_manager.m_3ecf0);
                        rgl_snprintf(lang_path, 0x400, "%sTextures/languages/%s/%s_%d.dds", get_base_path(),
                                     language.char_p(), module_name, i);
                    }
                }
                m_at_0xec = 0;
                if (type != 0)
                {
                    if ((m_flags & 8) != 0)
                    {
                        if (_IO_FILE *file = fcaseopen(lang_path, "r"))
                        {
                            fclose(file);
                            strcpy(path, lang_path);
                        }
                    }
                    if (_IO_FILE *file = fcaseopen(hd_path, "r"))
                    {
                        fclose(file);
                        strcpy(path, hd_path);
                        m_at_0xf0 = 1;
                    }
                    if (_IO_FILE *file = fcaseopen(plain_path, "r"))
                    {
                        fclose(file);
                        if (_IO_FILE *file2 = fcaseopen(path, "r"))
                        {
                            fclose(file2);
                            m_at_0xec = 1;
                        }
                        strcpy(path, plain_path);
                    }
                    else if (type == 2)
                    {
                        rgl_snprintf(plain_path, 0x400, "%s", m_name.char_p());
                        if (_IO_FILE *file = fcaseopen(plain_path, "r"))
                        {
                            fclose(file);
                            strcpy(path, plain_path);
                        }
                    }
                }
                rglString tex_path;
                if (module_ini_options.m_at_0x244 != 0)
                {
                    if ((m_flags & 0x10000000) != 0)
                    {
                        {
                            rglString with_ext(path);
                            rglString no_ext = rglString::get_no_extension(with_ext, '.');
                            tex_path = no_ext;
                        }
                        {
                            rglString suffix("_degraded_.dds");
                            tex_path.append(suffix);
                        }
                        if ((m_flags & 0x40) == 0)
                        {
                            if (_IO_FILE *file = fcaseopen(tex_path.char_p(), "r"))
                            {
                                fclose(file);
                                result = rgl_gc.d3dx_create_texture_from_file(
                                    tex_path.char_p(), 0xffffffff, 0xffffffff, 0xfffffffd, 0, (_D3DFORMAT)0,
                                    (_D3DPOOL)1, 0x80004, 0, 0, &m_handles[i]);
                            }
                            else
                            {
                                result = rgl_gc.d3dx_create_texture_from_file(
                                    path, 0xffffffff, 0xffffffff, 0xfffffffd, 0, (_D3DFORMAT)0, (_D3DPOOL)1,
                                    0x80004, num, 0, &m_handles[i]);
                            }
                        }
                    }
                    else if ((m_flags & 0x40) == 0)
                    {
                        result = rgl_gc.d3dx_create_texture_from_file(
                            path, 0xffffffff, 0xffffffff, 0xfffffffd, 0, (_D3DFORMAT)0, (_D3DPOOL)1, 0x80004,
                            num, 0, &m_handles[i]);
                    }
                }
                else if ((m_flags & 0x40) == 0)
                {
                    result = rgl_gc.d3dx_create_texture_from_file(path, 0xffffffff, 0xffffffff, 0xfffffffd, 0,
                                                                  (_D3DFORMAT)0, (_D3DPOOL)1, 0x80004, num, 0,
                                                                  &m_handles[i]);
                }
            }
        }
        m_loaded = 1;
    }
    else
    {
        m_loaded = 1;
    }
    return result;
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

extern rglString mod_dir;
extern rglCritical_section texture_load_critical_section;

// Queues the texture's file for the on-demand loader, unless a file with the
// same name was already found in the module directory (in which case the
// loader reads it from there). The HD path is used when the HD flag is set.
// WBRE_EQUIV _ZN10rglTexture17add_to_load_queueEv: identical calls and control flow (same mod-dir probe, HD/plain path probes, InMemoryFileData construction with the same field order, critical-section-guarded push_back, m_type=1); compiler codegen only - GCC swaps which of this/path-buffer/file-data lives in rbp vs rbx (target keeps this in rbp and file_data in rbx, ours spills file_data to a stack slot) and schedules the exit-block nops differently
void rglTexture::add_to_load_queue()
{
    char path[0x400];
    if (f_a8 != 0 || m_at_0xec != 0)
    {
        rgl_snprintf(path, 0x400, "%sTextures/%s", mod_dir.char_p(), m_name.char_p());
        _IO_FILE *file = fcaseopen(path, "r");
        if (file != 0)
        {
            fclose(file);
            goto queued;
        }
    }
    if (m_at_0xf0 != 0)
        rgl_snprintf(path, 0x400, "%sTexturesHD/%s", get_base_path(), m_name.char_p());
    else
        rgl_snprintf(path, 0x400, "%sTextures/%s", get_base_path(), m_name.char_p());
queued:
    InMemoryFileData *file_data;
    {
        rglString file_name(path);
        file_data = new InMemoryFileData;
        file_data->name = file_name;
        file_data->data = 0;
        file_data->size = 0;
        file_data->is_loaded = 0;
        file_data->owner = this;
    }
    if (rgl_config.m_at_0xb0 != 0)
        texture_load_critical_section.enter(true);
    rgl_rm.m_at_0x778.push_back(file_data);
    if (rgl_config.m_at_0xb0 != 0)
        texture_load_critical_section.leave(true);
    m_type = 1;
}
