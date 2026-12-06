// Reconstructed rglResource_manager member functions.

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <ctype.h>
#include <math.h>
#include <utility>
#include <sys/stat.h>

#include "rgl_gl_common.h"
#include "rgl_io.h"
#include "rgl_resource_manager.h"
#include "rgl_string.h"
#include "rgl_entity.h"
#include "rgl_mesh_bounds.h"
#include "rgl_mesh_lod.h"
#include "rgl_music_track.h"
#include "rgl_shader_extra.h"
#include "rgl_graphics_context.h"
#include "rgl_texture.h"

// Local definition matching the global module_ini_options; only the flag at
// 0x240 is needed by this TU.
struct Module_ini_options
{
    char pad_[0x240];
    int m_at_0x240; // 0x240 case-fold flag
    char pad_244[0x27c - 0x244];
    int m_at_0x27c; // 0x27c on-demand textures ini flag
};
extern Module_ini_options module_ini_options;

// Forward declaration of the global HLSL mode flag.
extern int rgl_HLSL_mode;

// Frame timers (per timer type); the deleter step uses timer 0.
extern float rgl_dt[5];
extern unsigned long rgl_cur_msec[5];

// WBRE_EQUIV _ZN19rglResource_manager20texture_deleter_stepERKx: identical accumulate/zero, >100 && >10.0s or negative-delta gate, delete_full loop with begin/end reloads and rebuild-on-delete; only register allocation, shift folding and branch polarity differ
int rglResource_manager::texture_deleter_step(long long const &delta_msec)
{
    float accum = rgl_dt[0] + rgl_rm.m_delete_accum;
    rgl_rm.m_delete_accum = accum;
    rglTexture **first = &*m_full_loaded_textures.begin();
    rglTexture **last = &*m_full_loaded_textures.end();
    int count = (int)(last - first);
    if ((count > 100 && accum > 10.0f) || delta_msec < 0)
    {
        rgl_rm.m_delete_accum = 0.0f;
        if (last != first)
        {
            int deleted = 0;
            unsigned long now = rgl_cur_msec[0];
            size_t i = 0;
            do
            {
                rglTexture *texture = first[i];
                if (delta_msec < (long long)(now - texture->m_0x100))
                {
                    texture->delete_full();
                    deleted++;
                    first = &*m_full_loaded_textures.begin();
                    last = &*m_full_loaded_textures.end();
                }
                i++;
            } while (i < (size_t)(last - first));
            rgl_rm.m_delete_accum = 0.0f;
            if (deleted)
                update_full_loaded_textures();
            return deleted;
        }
    }
    return 0;
}

// The current DirectX effect (HLSL techniques are restored against it).
extern rglOpenGL_effect *g_pEffect;

// 256-entry random lookup table used to spread texture degradation levels.
extern unsigned char rgl_hash[256];

// Forward declaration of the free function in rgl_util.cpp.
void set_rgl_need_to_reset_device(bool b);

// Forward declaration of the free function for image loading.
void clear_image_loading_memory_pool();

// WBRE_EQUIV _ZN19rglResource_manager27update_full_loaded_texturesEv: same clear()+filter+push_back sequence over m_rt_textures; only branch polarity, flag-test encoding (0xb9/0x10 vs 0xbb/0x10) and stack-slot placement of the pushed pointer differ
void rglResource_manager::update_full_loaded_textures()
{
    m_full_loaded_textures.clear();
    for (auto it = m_rt_textures.begin(); it != m_rt_textures.end(); ++it)
    {
        rglTexture *texture = *it;
        if (texture->m_level == 0 && (texture->m_flags & 0x10000000) && texture->m_type == 2)
            m_full_loaded_textures.push_back(texture);
    }
}

void rglResource_manager::add_full_loaded_texture(rglTexture *texture)
{
    m_full_loaded_textures.emplace_back(std::move(texture));
}

void rglResource_manager::return_render_target_texture(rglTexture *texture)
{
    *(unsigned int *)(reinterpret_cast<char *>(texture) + 0xa0) = 0;
}

void rglResource_manager::return_depth_stencil_surface(rglTexture *texture)
{
    *(unsigned int *)(reinterpret_cast<char *>(texture) + 0xa0) = 0;
}

void rglResource_manager::return_render_target_material(rglMaterial *material)
{
    *(unsigned int *)(reinterpret_cast<char *>(material) + 0xa0) = 0;
}

int rglResource_manager::invalidate_resources()
{
    for (auto it = m_rt_textures.begin(); it != m_rt_textures.end(); ++it)
    {
        rglTexture *tex = *it;
        if (tex->m_loaded != 0 && tex->m_level - 1 <= 2)
            tex->_delete_Imp();
    }
    m_at_0x580 = 0;
    m_at_0x588 = 0;
    m_default_material = 0;
    m_ui_font_material = 0;
    m_at_0x5a0 = 0;
    m_ui_font_background_material = 0;
    m_at_0x5b0 = 0;
    m_at_0x5b8 = 0;
    m_at_0x5c8 = 0;
    return 0;
}

int rglResource_manager::delete_resources()
{
    for (auto it = m_rt_textures.begin(); it != m_rt_textures.end(); ++it)
        (*it)->_delete();
    auto end = m_ondemand_textures.end();
    auto it = m_ondemand_textures.begin();
    while (it != end)
    {
        rglTexture *tex = *it;
        tex->m_level = 0;
        tex->m_flags = 0;
        tex->m_num_handles = 0;
        tex->m_at_0xc0 = 0;
        tex->m_at_0xc4 = 0;
        tex->m_at_0xc8 = 0;
        tex->m_loaded = 0;
        ++it;
    }
    return 0;
}

void rglResource_manager::delete_shaders() {}

// WBRE_EQUIV _ZN19rglResource_manager21delete_special_chunksERSt6vectorIP11rglResourceSaIS2_EE16rglResource_type: register allocation differs (target keeps vector in r13 and list sentinel in rbx; ours swaps r12/r13 and has an extra rdi setup around erase)
void rglResource_manager::delete_special_chunks(std::vector<rglResource *> &resources, rglResource_type type)
{
    for (size_t i = 0; i < resources.size(); ++i)
    {
        rglResource *res = resources[i];
        if (!res)
            continue;
        std::list<rglResource *>::iterator it = m_special_chunks.begin();
        while (it != m_special_chunks.end() && *it != res)
            ++it;
        if (it == m_special_chunks.end())
            continue;
        if (type != 0)
        {
            if ((*it)->resource_type() != type)
                continue;
        }
        if (*it)
            delete[] *it;
        m_special_chunks.erase(it);
        resources[i] = 0;
    }
}

void rglResource_manager::restore_hlsl_techniques()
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
        call.code = 10;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
}

void rglResource_manager::update_shader_quality()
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
        call.code = 11;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
}

void rglResource_manager::load_module() {}

rglMesh *rglResource_manager::new_mesh(rglString const &name)
{
    return 0;
}

unsigned long long rglResource_manager::get_total_rt_memory_usage(rglIO_text_stream &stream)
{
    return 0;
}

void rglResource_manager::update_shader_quality_Imp()
{
    update_material_shaders();
    set_rgl_need_to_reset_device(true);
}

// dir + name + ext, with the extension held in a named temporary (the pack
// loader builds the .trf and then the .brf name the same way).
static rglString __attribute__((always_inline))
rgl_process_stream_path(rglString const &dir, rglString const &name, char const *ext)
{
    rglString ext_str(ext);
    rglString const &e = ext_str;
    return dir + name + e;
}

// Loads a resource pack. `flag` picks the pack directory (0 = the common one
// below the base path, otherwise the module's Resource/ tree) and `b` asks for
// an in-place resource update: the .trf is re-read and written back out as the
// .brf instead of the .brf simply being loaded.
// WBRE_EQUIV _ZN19rglResource_manager14process_streamERK9rglStringib: same pack-name building, m_at_0x568 truncation, stat/difftime(mtime) freshness gate, text-stream load + comma warning, create_resources_from_stream, inlined brf export with its flush/close tail and the (b^1)>done byte-compare pack gate; only frame layout, register allocation and the inlined try_open/open lowering differ (2151B vs 2365B)
void rglResource_manager::process_stream(rglString const &name, int flag, bool b)
{
    rglString dir;
    if (flag == 0)
    {
        {
            rglString base(get_base_path());
            dir.append(base);
        }
        {
            rglString common("CommonRes/");
            dir.append(common);
        }
    }
    else
    {
        dir = m_at_0x610;
        {
            rglString resource("Resource/");
            dir.append(resource);
        }
    }

    rglString trf = rgl_process_stream_path(dir, name, ".trf");
    rglString brf = rgl_process_stream_path(dir, name, ".brf");

    m_at_0x568.resize(0);

    unsigned char done = 0;
    if (rgl_config.edit_mode != 0)
    {
        struct stat st_trf;
        struct stat st_brf;
        // A missing .brf counts as stale; otherwise the .trf has to be newer.
        if (stat(trf.char_p(), &st_trf) != -1 &&
            (stat(brf.char_p(), &st_brf) == -1 ||
             difftime(st_trf.st_mtim.tv_sec, st_brf.st_mtim.tv_sec) > 0.0))
        {
            rglInput_text_file_stream trf_stream;
            if (trf_stream.try_open(trf.char_p()))
            {
                if (strchr(trf_stream.m_b.char_p(), ',') != 0)
                    rgl_warning("make sure trf files exported without comma(,); use point(.) floating point "
                                "seperator ");
                create_resources_from_stream(trf_stream, brf, flag, b);
                trf_stream.f_150 = true;
                done = 1;
                if (!b)
                {
                    rglOutput_binary_file_stream brf_stream;
                    brf_stream.open(brf.char_p());
                    export_recent_resources_to_stream(brf_stream);
                    if (brf_stream.f_151)
                    {
                        if (brf_stream.m_flushed_length < brf_stream.m_b.length)
                        {
                            int remaining = brf_stream.m_b.length - brf_stream.m_flushed_length;
                            size_t written = fwrite(brf_stream.m_b.char_p() + brf_stream.m_flushed_length, 1,
                                                    remaining, brf_stream.m_file);
                            brf_stream.m_flushed_length = brf_stream.m_b.length;
                            fflush(brf_stream.m_file);
                            if ((int)written == remaining)
                                fclose(brf_stream.m_file);
                        }
                        else
                            fclose(brf_stream.m_file);
                        brf_stream.f_150 = true;
                        brf_stream.f_151 = false;
                    }
                }
            }
        }
    }

    // The target keeps `b` and `done` as bytes here and compares them unsigned
    // (b ^ 1 > done), so a non-canonical `bool` argument still loads the pack.
    if ((unsigned char)done < (unsigned char)(b ^ 1))
    {
        rglInput_binary_file_stream brf_stream;
        brf_stream.open(brf.char_p());
        create_resources_from_stream(brf_stream, brf, flag, false);
    }
}

int rglResource_manager::update_resources_on_file(rglString const &name, int const &flag)
{
    process_stream(name, flag, true);
    return 0;
}

// WBRE_EQUIV _ZN19rglResource_manager30get_free_render_target_textureEii10_D3DFORMATii20_D3DMULTISAMPLE_TYPE: identical test/set/restore order and create path; target keeps the result in a stack slot and the iterator in rbp, ours in registers with a rotated loop condition (register allocation/branch layout only)
rglTexture *rglResource_manager::get_free_render_target_texture(int w, int h, _D3DFORMAT fmt, int a, int b,
                                                                _D3DMULTISAMPLE_TYPE ms)
{
    rglTexture *result = 0;
    for (std::vector<rglTexture *>::iterator it = m_render_target_textures.begin();
         it != m_render_target_textures.end(); ++it)
    {
        rglTexture *tex = *it;
        if (tex->m_level == a && tex->m_at_0xc8 == b && tex->m_at_0xcc == fmt && tex->f_a0 == 0 &&
            tex->m_at_0xc0 == w && tex->m_at_0xc4 == h && tex->m_at_0xd4 == ms)
        {
            tex->f_a0 = 1;
            if (!tex->m_loaded)
                tex->restore();
            result = *it;
            break;
        }
    }
    if (result)
        return result;

    rglTexture *tex = new rglTexture[1];
    tex->m_loaded = 0;
    tex->m_at_0xb0 = -1;
    tex->m_level = 0;
    tex->m_flags = 0;
    tex->m_num_handles = 0;
    tex->m_at_0xc0 = 0x80;
    tex->m_at_0xc4 = 0x80;
    tex->m_at_0xc8 = 0;
    tex->m_at_0xcc = 0;
    tex->m_at_0xd0 = 0;
    tex->m_at_0xd4 = 0;
    tex->m_handles = 0;
    tex->m_depth_stencil = 0xffffffff;
    tex->m_surface = 0xffffffff;
    tex->m_cube = 0xffffffff;
    tex->m_at_0xec = 0;
    tex->m_at_0xf0 = 0;
    tex->m_type = 0;
    tex->m_cur_handle = 0;
    tex->m_0x100 = 0;
    tex->m_0x10c = 0;
    tex->m_at_0x110 = -1;
    tex->m_name = "render_target";
    tex->m_at_0xc4 = h;
    tex->m_level = a;
    tex->m_at_0xc8 = b;
    tex->m_at_0xc0 = w;
    tex->m_at_0xcc = fmt;
    tex->m_at_0xd4 = ms;
    m_special_chunks.push_back(tex);
    m_rt_textures.push_back(tex);
    tex->f_a0 = 1;
    tex->restore();
    m_render_target_textures.push_back(tex);
    return tex;
}

rglTexture *rglResource_manager::get_free_depth_stencil_surface(int w, int h, _D3DFORMAT fmt,
                                                                _D3DMULTISAMPLE_TYPE ms)
{
    return get_free_render_target_texture(w, h, fmt, 2, 0, ms);
}

int rglResource_manager::get_first_mesh_index_in_order(char const &c)
{
    char ch = c;
    if (module_ini_options.m_at_0x240)
        ch = tolower(ch);
    return m_mesh_index_in_order[ch];
}

// WBRE_EQUIV _ZN19rglResource_manager29get_texture_degradation_levelEi: identical branch tree, hash mask and threshold expressions; GCC 5.4 hoists the shared (float)value*0.0625 conversion into the module-test block instead of recomputing it in each on-demand leaf, so instruction layout and size differ (376 vs 394)
int rglResource_manager::get_texture_degradation_level(int level)
{
    unsigned char value = rgl_hash[(level + 0x4ae3) & 0xff] & 0xf;
    if (module_ini_options.m_at_0x27c != 0)
    {
        int detail = rgl_config.m_at_0xa8;
        if (detail > 0x4a)
            return (float)value * 0.0625f < (100.0f - (float)detail) / 25.0f;
        if (detail > 0x31)
            return ((float)value * 0.0625f < (100.0f - (float)detail) / 50.0f) + 1;
        if (detail <= 0x18)
            return ((float)value * 0.0625f < (25.0f - (float)detail) / 25.0f) + 3;
        return ((float)value * 0.0625f < (100.0f - (float)detail) / 75.0f) + 2;
    }
    else
    {
        int detail = rgl_config.m_at_0xa8;
        float f = (float)value * 0.0625f;
        if (detail <= 0x18)
            return (f < (25.0f - (float)detail) / 25.0f) + 1;
        return f < (100.0f - (float)detail) / 75.0f;
    }
}

// WBRE_EQUIV _ZN19rglResource_manager21update_meshes_orderedEv: register allocation differs (target keeps begin/end in rbx/r13 and size in r12; ours uses rbp/rbx and r13) cascading through the whole function; logic identical
// WBRE_EQUIV _ZN19rglResource_manager36remove_gamma_from_mesh_vertex_colorsEv: packing order matches (B,A,G,R) but GCC materialises each channel mask/inversion differently (cmova on the shifted value vs mov mask+cmovbe) and rotates the outer iterator loop; semantics identical
void rglResource_manager::remove_gamma_from_mesh_vertex_colors()
{
    if (rgl_HLSL_mode == 0)
        return;
    for (auto it = m_at_0x40.begin(); it != m_at_0x40.end(); ++it)
    {
        rglMesh *mesh = static_cast<rglMesh *>(*it);
        if ((mesh->f_158 & 0x1000000) != 0 || !mesh->has_own_faces)
            continue;
        int count = (int)mesh->face_corners.size();
        for (int i = 0; i < count; ++i)
        {
            unsigned int color = mesh->face_corners[i].u0;
            float b = powf((float)((color >> 16) & 0xff) / 255.0f, 2.2f);
            float g = powf((float)((color >> 8) & 0xff) / 255.0f, 2.2f);
            float r = powf((float)(color & 0xff) / 255.0f, 2.2f);
            unsigned int a = (unsigned int)(((float)(color >> 24) / 255.0f) * 256.0f);
            mesh->face_corners[i].u0 = mesh->face_corners[i].u2 =
                ((unsigned int)(b * 256.0f) > 254 ? 0xff0000 : (unsigned int)(b * 256.0f) << 16) |
                (a > 254 ? 0xff000000 : a << 24) |
                ((unsigned int)(g * 256.0f) > 254 ? 0xff00 : (unsigned int)(g * 256.0f) << 8) |
                ((int)(r * 256.0f) >= 255 ? 0xff : (int)(r * 256.0f));
        }
        mesh->f_158 |= 0x1000000;
    }
}

void rglResource_manager::update_meshes_ordered()
{
    m_at_0x58 = m_at_0x40;
    if (module_ini_options.m_at_0x240)
    {
        for (size_t i = 0; i < m_at_0x58.size(); ++i)
            static_cast<rglMesh *>(m_at_0x58[i])->m_name.convert_to_lowercase();
    }
    if (m_at_0x58.begin() != m_at_0x58.end())
        std::sort(m_at_0x58.begin(), m_at_0x58.end(), rgl_compare_meshes_to_abc);
    int max = (int)m_at_0x58.size() - 1;
    for (int i = 0; i < 256; ++i)
    {
        int lo = 0;
        int hi = max;
        while (lo < hi - 1)
        {
            int mid = (lo + hi) >> 1;
            char c = static_cast<rglMesh *>(m_at_0x58[mid])->m_name[0];
            if (c < i)
                lo = mid;
            else
                hi = mid;
        }
        m_mesh_index_in_order[i] = lo > 0 ? lo + 1 : 0;
    }
    m_at_0x470 = 1;
}

int rglResource_manager::init_resources(int type, rglString const &name, int const &index)
{
    if (index < 0)
    {
        for (auto it = m_rt_textures.begin(); it != m_rt_textures.end(); ++it)
            (*it)->init(type, name);
        init_shaders();
        if (rgl_HLSL_mode != 0)
        {
            create_hlsl_techniques();
            restore_hlsl_techniques_Imp(g_pEffect);
        }
        for (auto it = m_materials.begin(); it != m_materials.end(); ++it)
            (*it)->shader = rgl_rm.get_working_shader((*it)->m_at_0xb8);
        return 0;
    }
    m_rt_textures[index]->init(type, name);
    if ((size_t)index != m_rt_textures.size() - 1)
        return 0;
    directx_buffer_cs.leave(true);
    directx_cs.enter(true);
    directx_buffer_cs.enter(true);
    init_shaders();
    if (rgl_HLSL_mode != 0)
    {
        create_hlsl_techniques();
        restore_hlsl_techniques_Imp(g_pEffect);
    }
    directx_cs.leave(true);
    for (auto it = m_materials.begin(); it != m_materials.end(); ++it)
        (*it)->shader = rgl_rm.get_working_shader((*it)->m_at_0xb8);
    return 0;
}

void rglResource_manager::init_shaders()
{
    auto it = m_shader_objects.begin();
    auto end = m_shader_objects.end();
    while (it != end)
    {
        char *obj = (char *)*it;
        if (obj[0x380] == 0)
            obj[0x380] = 1;
        it++;
    }
}

// WBRE_EQUIV _ZN19rglResource_manager23get_reference_meta_meshERK9rglString: register allocation swaps this/name (r12 vs rbp) and GCC rotates the search loop; grow path is inlined as in the target, logic identical
rglMeta_mesh *rglResource_manager::get_reference_meta_mesh(rglString const &name)
{
    std::vector<rglMeta_mesh *>::iterator it = m_meta_meshes.begin();
    while (it != m_meta_meshes.end())
    {
        std::vector<rglMeta_mesh *>::iterator cur = it++;
        if ((*cur)->name.same_as(name))
            return *cur;
    }
    rglMeta_mesh *mesh = create_meta_mesh_copy(name, true);
    mesh->name = name;
    m_meta_meshes.emplace_back(mesh);
    return mesh;
}

rglMaterial *rglResource_manager::get_material(rglString const &name)
{
    rglMaterial *m = 0;
    std::vector<rglMaterial *>::iterator it = m_materials.begin();
    while (!m && it != m_materials.end())
    {
        if ((*it)->m_name.same_as(name))
            m = *it;
        ++it;
    }
    if (m)
        return m;
    rgl_post_warning_line("WARNING: Unable to find material %s", name.char_p());
    if (name != "default")
        return get_default_material();
    rgl_warning("default material could not be found!");
    return m_materials[0];
}

rglMaterial *rglResource_manager::get_dynamic_material(rglString const &name, rglString const &shader_name,
                                                       unsigned int flags)
{
    std::vector<rglMaterial *>::iterator it = m_materials.begin();
    while (it != m_materials.end())
    {
        if ((*it)->m_name.same_as(name))
            return *it;
        ++it;
    }
    rglMaterial *m = new rglMaterial[1];
    m_special_chunks.push_back(m);
    m->m_name = name;
    m->flags = flags;
    m->m_at_0xb8 = shader_name;
    for (int i = 0; i < 5; i++)
        m->textures[i] = 0;
    m->f_150 = 1.0f;
    m->f_154 = 1.0f;
    m->f_158 = 1.0f;
    m->f_160 = 1.0f;
    m->shader = rgl_rm.get_working_shader(m->m_at_0xb8);
    int flag = 0;
    rglString reg_name("dynamic_material");
    register_resource(m, reg_name, flag);
    return m;
}

// WBRE_EQUIV _ZN19rglResource_manager17register_resourceEP11rglResourceRK9rglStringRKi: identical name-index insert, per-type duplicate warnings, id counters, mesh-name check and final pointer push; target inlines/reorders the same_as loops and uses rglResource*-typed vector helpers where our cached header keeps rglBody/rglSkeleton_anim/0x568 as void*, so code layout and helper symbols differ
void rglResource_manager::register_resource(rglResource *resource, rglString const &name, int const &index)
{
    resource->f_a4 = -1;
    for (size_t i = 0; i < m_at_0x10.size(); ++i)
    {
        if (name.same_as(m_at_0x10[i]))
        {
            resource->f_a4 = (int)i;
            goto found;
        }
    }
    resource->f_a4 = (int)m_at_0x10.size();
    m_at_0x10.push_back(name);

found:
    resource->f_a8 = index;

    if (resource->resource_type() == 1)
    {
        if (rgl_config.edit_mode != 0)
        {
            for (std::vector<rglMesh *>::iterator it = m_at_0x40.begin(); it != m_at_0x40.end(); ++it)
            {
                if ((*it)->m_name.same_as(resource->m_name))
                    rgl_post_warning_line("attempt to reregister mesh %s->new mesh will be ignored",
                                          (*it)->m_name.char_p());
            }
        }
        if (resource->m_name.get_length() < 2)
            rgl_error("Mesh names should have at least 2 characters: rename \"%s\", in file \"%s\"",
                      resource->m_name.char_p(), name.char_p());
        rglMesh *mesh = static_cast<rglMesh *>(resource);
        m_at_0x40.push_back(mesh);
        m_at_0x470 = 0;
    }
    else if (resource->resource_type() == 2)
    {
        if (rgl_config.edit_mode != 0)
        {
            for (std::vector<rglTexture *>::iterator it = m_rt_textures.begin(); it != m_rt_textures.end();
                 ++it)
            {
                if (resource->m_name.get_length() != 0 && (*it)->m_name.get_length() != 0 &&
                    (*it)->m_name.same_as(resource->m_name))
                    rgl_post_warning_line("attempt to reregister texture %s->new texture will be ignored",
                                          (*it)->m_name.char_p());
            }
        }
        rglTexture *texture = static_cast<rglTexture *>(resource);
        texture->m_at_0xb0 = m_at_0x0;
        if (++m_at_0x0 > 1000)
            m_at_0x0 = 1;
        m_rt_textures.push_back(texture);
    }
    else if (resource->resource_type() == 4)
    {
        if (rgl_config.edit_mode != 0)
        {
            for (std::vector<void *>::iterator it = m_shader_objects.begin(); it != m_shader_objects.end();
                 ++it)
            {
                rglResource *other = static_cast<rglResource *>(*it);
                if (resource->m_name.get_length() != 0 && other->m_name.get_length() != 0 &&
                    other->m_name.same_as(resource->m_name))
                    rgl_post_warning_line("attempt to reregister shader %s->new shader will be ignored",
                                          other->m_name.char_p());
            }
        }
        rglShader *shader = static_cast<rglShader *>(resource);
        shader->index = m_at_0x8;
        if (++m_at_0x8 > 1000)
            m_at_0x8 = 1;
        m_shader_objects.emplace_back(static_cast<void *>(shader));
    }
    else if (resource->resource_type() == 3)
    {
        if (rgl_config.edit_mode != 0)
        {
            for (std::vector<rglMaterial *>::iterator it = m_materials.begin(); it != m_materials.end(); ++it)
            {
                if (resource->m_name.get_length() != 0 && (*it)->m_name.get_length() != 0 &&
                    (*it)->m_name.same_as(resource->m_name))
                    rgl_post_warning_line("attempt to reregister material %s->new material will be ignored",
                                          (*it)->m_name.char_p());
            }
        }
        rglMaterial *material = static_cast<rglMaterial *>(resource);
        material->index = m_rt_material_index;
        if (++m_rt_material_index > 1000)
            m_rt_material_index = 1;
        m_materials.push_back(material);
    }
    else if (resource->resource_type() == 6)
    {
        if (rgl_config.edit_mode != 0)
        {
            for (std::vector<void *>::iterator it = m_bodies.begin(); it != m_bodies.end(); ++it)
            {
                rglResource *other = static_cast<rglResource *>(*it);
                if (other->m_name.same_as(resource->m_name))
                    rgl_post_warning_line("attempt to reregister body %s->new body will be ignored",
                                          other->m_name.char_p());
            }
        }
        m_bodies.emplace_back(static_cast<void *>(resource));
    }
    else if (resource->resource_type() == 7)
    {
        if (rgl_config.edit_mode != 0)
        {
            for (std::vector<rglSkeleton_model *>::iterator it = m_skeleton_models.begin();
                 it != m_skeleton_models.end(); ++it)
            {
                if ((*it)->m_name.same_as(resource->m_name))
                    rgl_post_warning_line(
                        "attempt to reregister skeleton model %s->new skeleton model will be ignored",
                        (*it)->m_name.char_p());
            }
        }
        rglSkeleton_model *model = static_cast<rglSkeleton_model *>(resource);
        m_skeleton_models.emplace_back(std::move(model));
    }
    else if (resource->resource_type() == 8)
    {
        if (rgl_config.edit_mode != 0)
        {
            for (std::vector<void *>::iterator it = m_skeleton_anims.begin(); it != m_skeleton_anims.end();
                 ++it)
            {
                rglResource *other = static_cast<rglResource *>(*it);
                if (other->m_name.same_as(resource->m_name))
                    rgl_post_warning_line(
                        "attempt to reregister skeleton anim %s->new skeleton anim will be ignored",
                        other->m_name.char_p());
            }
        }
        m_skeleton_anims.emplace_back(static_cast<void *>(resource));
    }
    else
    {
        rgl_error("Unrecognized resource type.");
    }

    m_at_0x568.push_back(resource);
}

rglMaterial *rglResource_manager::get_material_for_mesh(rglString const &material_name,
                                                        rglString const &mesh_name)
{
    rglMaterial *m = 0;
    std::vector<rglMaterial *>::iterator it = m_materials.begin();
    while (!m && it != m_materials.end())
    {
        if ((*it)->m_name.same_as(material_name))
            m = *it;
        ++it;
    }
    if (m)
        return m;
    rgl_post_warning_line("WARNING: Unable to find material %s for mesh %s", material_name.char_p(),
                          mesh_name.char_p());
    if (material_name != "default")
        return get_default_material();
    rgl_warning("default material could not be found!");
    return m_materials[0];
}

// WBRE_EQUIV _ZN19rglResource_manager11search_meshERK9rglString: loop rotation (target tests the end iterator at the top, ours at the bottom) and the binary-search upper bound sits in a register rather than a stack slot; semantics identical
rglMesh *rglResource_manager::search_mesh(rglString const &name)
{
    rglString key(name);
    if (module_ini_options.m_at_0x240)
        key.convert_to_lowercase();
    if (!m_at_0x470)
    {
        std::vector<rglMesh *>::iterator it = m_at_0x40.begin();
        while (it != m_at_0x40.end())
        {
            if (static_cast<rglMesh *>(*it)->m_name.same_as(key))
                return static_cast<rglMesh *>(*it);
            ++it;
        }
        return 0;
    }
    char *key_str = key.char_p();
    char first = key[0];
    if (module_ini_options.m_at_0x240)
        first = tolower(first);
    int lo = m_mesh_index_in_order[first] - 1;
    char next = key[0] + 1;
    if (module_ini_options.m_at_0x240)
        next = tolower(next);
    int hi = m_mesh_index_in_order[next] + 1;
    if (lo > hi)
        hi = (int)m_at_0x58.size() - 1;
    rglMesh *found = 0;
    int hi_minus = hi - 1;
    while (lo < hi_minus)
    {
        int mid = (lo + hi) >> 1;
        int cmp = strcmp(key_str, static_cast<rglMesh *>(m_at_0x58[mid])->m_name.char_p());
        if (cmp < 0)
        {
            hi = mid;
            hi_minus = mid - 1;
        }
        else
        {
            lo = mid;
            if (cmp == 0)
            {
                found = static_cast<rglMesh *>(m_at_0x58[mid]);
                lo = hi;
            }
        }
    }
    return found;
}

// WBRE_EQUIV _ZN19rglResource_manager27get_mesh_and_lods_with_nameERK9rglString: pointer-based loop with recomputed begin/end, different register assignment and inlined vector grow path; semantics identical
std::vector<rglMesh *> rglResource_manager::get_mesh_and_lods_with_name(rglString const &name)
{
    rglString key(name);
    if (module_ini_options.m_at_0x240)
        key.convert_to_lowercase();
    std::vector<rglMesh *> result;
    int length = key.length;
    if (length < 2)
    {
        rgl_warning("Incorrect base name: %s", key.char_p());
        return result;
    }
    char c0 = key[0];
    char c1 = key[1];
    int index = get_first_mesh_index_in_order(c0);
    if ((size_t)index >= m_at_0x58.size())
        return result;
    bool found = false;
    for (; (size_t)index < m_at_0x58.size(); ++index)
    {
        rglMesh *mesh = static_cast<rglMesh *>(m_at_0x58[index]);
        if (mesh->m_name[0] != c0)
            return result;
        if (mesh->m_name[1] != c1)
        {
            if (found)
                return result;
            continue;
        }
        if (!mesh->m_name.begins_with(key))
        {
            if (found)
                return result;
            continue;
        }
        if (mesh->m_name.length == length)
        {
            result.push_back(mesh);
            found = true;
            continue;
        }
        if (mesh->m_name[length] != '.')
        {
            found = true;
            continue;
        }
        if (length + 4 >= mesh->m_name.length)
        {
            found = true;
            continue;
        }
        if (mesh->m_name[length + 1] != 'l' && mesh->m_name[length + 1] != 'L')
        {
            found = true;
            continue;
        }
        if (mesh->m_name[length + 2] != 'o' && mesh->m_name[length + 2] != 'O')
        {
            found = true;
            continue;
        }
        if (mesh->m_name[length + 3] != 'd' && mesh->m_name[length + 3] != 'D')
        {
            found = true;
            continue;
        }
        result.push_back(mesh);
        found = true;
    }
    return result;
}

// WBRE_EQUIV _ZN19rglResource_manager25get_meshes_with_base_nameERK9rglString: register allocation differs (target keeps the return vector in r15 and c0/c1 in stack slots, ours uses r14b/r15b/rbp); branch structure, order and semantics identical
std::vector<rglMesh *> rglResource_manager::get_meshes_with_base_name(rglString const &name)
{
    std::vector<rglMesh *> result;
    rglString key(name);
    if (module_ini_options.m_at_0x240)
        key.convert_to_lowercase();
    rglString suffix;
    int length = key.length;
    if (length < 2)
    {
        rgl_warning("Incorrect base name: %s", key.char_p());
        return result;
    }
    char c0 = key[0];
    char c1 = key[1];
    int index = get_first_mesh_index_in_order(c0);
    if ((size_t)index >= m_at_0x58.size())
        return result;
    bool found = false;
    for (; (size_t)index < m_at_0x58.size(); ++index)
    {
        rglMesh *mesh = static_cast<rglMesh *>(m_at_0x58[index]);
        if (mesh->m_name[0] != c0)
            return result;
        if (mesh->m_name[1] != c1)
        {
            if (found)
                return result;
            continue;
        }
        if (!mesh->m_name.begins_with(key))
        {
            if (found)
                return result;
            continue;
        }
        if (mesh->m_name.length == length || length + 4 >= mesh->m_name.length)
        {
            result.push_back(std::move(mesh));
            found = true;
            continue;
        }
        if (mesh->m_name[length + 1] != 'l' && mesh->m_name[length + 1] != 'L')
        {
            result.push_back(std::move(mesh));
            found = true;
            continue;
        }
        if (mesh->m_name[length + 2] != 'o' && mesh->m_name[length + 2] != 'O')
        {
            result.push_back(std::move(mesh));
            found = true;
            continue;
        }
        if (mesh->m_name[length + 3] != 'd' && mesh->m_name[length + 3] != 'D')
        {
            result.push_back(std::move(mesh));
            found = true;
            continue;
        }
        found = true;
    }
    return result;
}

rglMesh *rglResource_manager::get_mesh(rglString const &name)
{
    rglMesh *mesh = search_mesh(name);
    if (mesh)
        return mesh;
    rgl_post_warning_line("get_object failed for mesh: %s", name.char_p());
    if (!m_fallback_mesh)
    {
        rglString fallback("battle_track");
        m_fallback_mesh = get_mesh(fallback);
    }
    return m_fallback_mesh;
}

void rglResource_manager::restore_hlsl_techniques_Imp(rglOpenGL_effect *effect)
{
    for (auto it = m_ondemand_textures.begin(); it != m_ondemand_textures.end(); ++it)
        reinterpret_cast<rglHLSLTechnique *>(*it)->restore(effect);
}

int rglResource_manager::delete_image_textures()
{
    for (auto it = m_rt_textures.begin(); it != m_rt_textures.end(); ++it)
    {
        if ((*it)->m_level == 0)
            (*it)->_delete();
    }
    return 0;
}

int rglResource_manager::delete_image_textures_for_newconfig(bool b1, bool b2)
{
    for (auto it = m_rt_textures.begin(); it != m_rt_textures.end(); ++it)
    {
        rglTexture *tex = *it;
        if (tex->m_level == 0 && b1 && (tex->m_flags & 2) == 0)
            tex->_delete();
    }
    return 0;
}

int rglResource_manager::init_image_textures()
{
    for (auto it = m_rt_textures.begin(); it != m_rt_textures.end(); ++it)
    {
        if ((*it)->m_level == 0)
            (*it)->init(2, m_at_0x610);
    }
    clear_image_loading_memory_pool();
    return 0;
}

// WBRE_EQUIV _ZN19rglResource_manager13get_techniqueERK9rglString: same scan of m_ondemand_textures calling same_as on each name and skipping null entries; GCC rotates the loop (entry check plus two back edges) and keeps begin/this in rbp/r12 instead of rbx/r12
rglTexture *rglResource_manager::get_technique(rglString const &name)
{
    for (std::vector<rglTexture *>::iterator it = m_ondemand_textures.begin();
         it != m_ondemand_textures.end(); ++it)
    {
        if ((*it)->m_name.same_as(name))
        {
            if (*it)
                return *it;
        }
    }
    return 0;
}

// WBRE_EQUIV _ZN19rglResource_manager22create_hlsl_techniquesEv: same m_shader_objects walk and lazy add_technique store into shader+0x378 for HLSL shaders; ours places the call in the loop's cold block and rotates the increment/end test, semantics identical
void rglResource_manager::create_hlsl_techniques()
{
    for (std::vector<void *>::iterator it = m_shader_objects.begin(); it != m_shader_objects.end(); ++it)
    {
        rglShader *shader = (rglShader *)*it;
        if ((shader->f_ac & 0x20000000) != 0 && !shader->m_technique)
            shader->m_technique = add_technique(shader->f_288);
    }
}

// WBRE_EQUIV _ZN19rglResource_manager13add_techniqueERK9rglString: target inlines the std::vector grow path (_M_emplace_back_aux); ours calls it out of line and spills the local for the stack protector
void *rglResource_manager::add_technique(rglString const &name)
{
    rglTexture *technique = get_technique(name);
    if (technique)
        return technique;
    technique = (rglTexture *)new rglHLSLTechnique[1];
    technique->m_name = name;
    m_special_chunks.push_back(technique);
    m_ondemand_textures.push_back(technique);
    return technique;
}

// WBRE_EQUIV _ZN19rglResource_manager10get_shaderERK9rglStringb: same m_shader_objects walk by m_name.same_as, warn-gated def_shader fallback into 0x580 with rgl_warning; only loop rotation, register allocation and return-path merging differ
rglShader *rglResource_manager::get_shader(rglString const &name, bool warn)
{
    std::vector<void *>::iterator it = m_shader_objects.begin();
    while (it != m_shader_objects.end())
    {
        if (((rglShader *)*it)->m_name.same_as(name))
        {
            if (*it)
                return (rglShader *)*it;
        }
        ++it;
    }
    if (!warn)
        return 0;
    if (!m_at_0x580)
    {
        rglString def("def_shader");
        m_at_0x580 = get_shader(def, true);
    }
    rgl_warning("Shader could not be found: %s", name.char_p());
    return (rglShader *)m_at_0x580;
}

rglShader *rglResource_manager::get_working_shader(rglString const &name)
{
    rglShader *shader = get_shader(name, true);
    if (rgl_HLSL_mode != 0)
    {
        if (!m_at_0x580)
        {
            rglString def("def_shader");
            m_at_0x580 = get_shader(def, true);
        }
        if (!m_at_0x580)
            rgl_error("Unable to Find default shader!");
    }
    else
    {
        if (!m_at_0x588)
        {
            rglString def("def_shader_ffp");
            m_at_0x588 = get_shader(def, true);
        }
        if (!m_at_0x588)
            rgl_error("Unable to Find default shader!");
    }
    return shader;
}

void rglResource_manager::validate_core_textures(rglString const &name)
{
    int i = 0;
    while (m_core_textures.size() > (size_t)i)
    {
        m_core_textures[i]->init(1, name);
        ++i;
    }
}

void rglResource_manager::invalidate_hlsl_techniques()
{
    if (rgl_HLSL_mode != 0)
    {
        auto it = m_ondemand_textures.begin();
        auto end = m_ondemand_textures.end();
        while (it != end)
        {
            rglTexture *tex = *it;
            tex->m_level = 0;
            tex->m_flags = 0;
            tex->m_num_handles = 0;
            tex->m_at_0xc0 = 0;
            tex->m_at_0xc4 = 0;
            tex->m_at_0xc8 = 0;
            tex->m_loaded = 0;
            ++it;
        }
    }
}

int rglResource_manager::restore_resources(rglOpenGL_effect *effect)
{
    int count = 0;
    auto it = m_rt_textures.begin();
    while (it != m_rt_textures.end())
    {
        rglTexture *tex = *it;
        if (tex->f_a0 > 0)
        {
            if (tex->m_flags & 0x20000000)
            {
                if (count <= 19)
                {
                    tex->restore_Imp();
                    ++count;
                }
            }
            else
                tex->restore_Imp();
        }
        ++it;
    }
    return 0;
}

// WBRE_EQUIV _ZN19rglResource_manager28delete_render_target_textureEP10rglTexture: identical enter/_delete_Imp/find-erase sequence for m_rt_textures, m_special_chunks and m_render_target_textures then leave; only vector find/erase lowering and register allocation differ
void rglResource_manager::delete_render_target_texture(rglTexture *texture)
{
    directx_buffer_cs.enter(true);
    texture->_delete_Imp();

    std::vector<rglTexture *>::iterator it = std::find(m_rt_textures.begin(), m_rt_textures.end(), texture);
    if (it != m_rt_textures.end())
    {
        delete[] texture;
        m_rt_textures.erase(it);
    }

    for (std::list<rglResource *>::iterator lit = m_special_chunks.begin(); lit != m_special_chunks.end();
         ++lit)
    {
        if (*lit == texture)
        {
            m_special_chunks.erase(lit);
            break;
        }
    }

    std::vector<rglTexture *>::iterator it2 =
        std::find(m_render_target_textures.begin(), m_render_target_textures.end(), texture);
    if (it2 != m_render_target_textures.end())
        m_render_target_textures.erase(it2);

    directx_buffer_cs.leave(true);
}

// WBRE_EQUIV _ZN19rglResource_manager29delete_render_target_materialEP11rglMaterial: identical delete/erase sequence for material, special-chunk list and render-target vector; only vector find/erase lowering and register allocation differ
void rglResource_manager::delete_render_target_material(rglMaterial *material)
{
    if (material->textures[0])
        delete_render_target_texture(material->textures[0]);

    std::vector<rglMaterial *>::iterator it = std::find(m_materials.begin(), m_materials.end(), material);
    if (it != m_materials.end())
    {
        delete[] material;
        m_materials.erase(it);
    }

    for (std::list<rglResource *>::iterator lit = m_special_chunks.begin(); lit != m_special_chunks.end();
         ++lit)
    {
        if (*lit == material)
        {
            m_special_chunks.erase(lit);
            break;
        }
    }

    std::vector<rglMaterial *>::iterator it2 = std::find(m_at_0x4c0.begin(), m_at_0x4c0.end(), material);
    if (it2 != m_at_0x4c0.end())
        m_at_0x4c0.erase(it2);
}

// WBRE_EQUIV _ZN19rglResource_manager38garbage_collect_render_target_texturesEb: identical restart-scan/free-count loop over m_render_target_textures with the same level/f_a0/format gates; only register allocation (target keeps this in rbx and the count in r12) and the merge of the two format compares differ
int rglResource_manager::garbage_collect_render_target_textures(bool b)
{
    int freed = 0;
    for (;;)
    {
        bool deleted = false;
        for (std::vector<rglTexture *>::iterator it = m_render_target_textures.begin();
             it != m_render_target_textures.end(); ++it)
        {
            rglTexture *texture = *it;
            if (texture->m_level != 1 && texture->m_level != 2)
                continue;
            if (texture->f_a0)
                continue;
            if (!b)
            {
                int fmt = texture->m_at_0xcc;
                if (fmt == 0x71 || fmt == 0x24)
                    continue;
            }
            ++freed;
            delete_render_target_texture(texture);
            deleted = true;
            break;
        }
        if (!deleted)
            return freed;
    }
}

// WBRE_EQUIV _ZN19rglResource_manager8get_bodyERK9rglString: identical name scan over m_bodies comparing each entry's m_name and the same char_p + rgl_post_warning_line fallback returning the first entry; only loop rotation (ours enters with a jmp to the bottom test) and register allocation differ
void *rglResource_manager::get_body(rglString const &name)
{
    std::vector<void *>::iterator it = m_bodies.begin();
    while (it != m_bodies.end())
    {
        void *body = *it;
        ++it;
        if (((rglResource *)body)->m_name.same_as(name))
            return body;
    }
    rgl_post_warning_line("get_object failed for body: %s", name.char_p());
    return *m_bodies.begin();
}

// WBRE_EQUIV _ZN19rglResource_manager17get_skeleton_animERK9rglString: identical to get_body over m_skeleton_anims with the "get_skeleton_anim failed for: %s" warning; only loop rotation and register allocation differ
void *rglResource_manager::get_skeleton_anim(rglString const &name)
{
    std::vector<void *>::iterator it = m_skeleton_anims.begin();
    while (it != m_skeleton_anims.end())
    {
        void *anim = *it;
        ++it;
        if (((rglResource *)anim)->m_name.same_as(name))
            return anim;
    }
    rgl_post_warning_line("get_skeleton_anim failed for: %s", name.char_p());
    return *m_skeleton_anims.begin();
}

// WBRE_EQUIV _ZN19rglResource_manager25get_dynamic_image_textureERK9rglStringS2_i: body identical; only the vector loop comparison operand order and the compiler-generated EH landing-pad block order (delete[] vs rglString dtor) differ
rglTexture *rglResource_manager::get_dynamic_image_texture(rglString const &name, rglString const &image_name,
                                                           int flags)
{
    rglString full(image_name);
    full.append(name);
    rglTexture *texture;
    _IO_FILE *file = fcaseopen(full.char_p(), "r");
    if (!file)
        texture = rgl_rm.get_texture(name, true);
    else
    {
        fclose(file);
        for (auto it = m_rt_textures.begin(); it != m_rt_textures.end(); ++it)
        {
            if ((*it)->m_name.same_as(full))
                return *it;
        }
        directx_buffer_cs.leave(true);
        directx_cs.enter(true);
        directx_buffer_cs.enter(true);
        rglTexture *tex = new rglTexture[1];
        tex->m_loaded = 0;
        tex->m_at_0xb0 = -1;
        tex->m_level = 0;
        tex->m_handles = 0;
        tex->m_depth_stencil = 0xffffffff;
        tex->m_surface = 0xffffffff;
        tex->m_cube = 0xffffffff;
        tex->m_num_handles = 0;
        tex->m_at_0xc0 = 0x80;
        tex->m_at_0xc4 = 0x80;
        tex->m_at_0xd0 = 0;
        tex->m_at_0xcc = 0;
        tex->m_0x10c = 0;
        tex->m_at_0x110 = -1;
        tex->m_at_0xc8 = 0;
        tex->m_at_0xd4 = 0;
        tex->m_type = 0;
        tex->m_cur_handle = 0;
        tex->m_0x100 = 0;
        tex->m_at_0xec = 0;
        tex->m_flags = 0;
        tex->m_at_0xf0 = 0;
        m_special_chunks.push_back(tex);
        tex->m_name = full;
        tex->m_flags = flags;
        {
            rglString empty("");
            tex->init_Imp(2, empty);
        }
        int flag = 0;
        register_resource(tex, image_name, flag);
        directx_cs.leave(true);
        texture = tex;
    }
    return texture;
}

// WBRE_EQUIV _ZN19rglResource_manager31get_free_render_target_materialEii10_D3DFORMATi: identical test order and create path; only register allocation (target keeps this in rbp/begin in rbx, ours in rbx/r12 with a rotated loop) and the fmt spill differ
rglMaterial *rglResource_manager::get_free_render_target_material(int w, int h, _D3DFORMAT fmt, int x)
{
    rglMaterial *result = 0;
    std::vector<rglMaterial *>::iterator it = m_at_0x4c0.begin();
    while (!result && it != m_at_0x4c0.end())
    {
        rglMaterial *m = *it;
        rglTexture *tex = m->textures[0];
        if (tex && tex->m_level == 1 && tex->m_at_0xc8 == x && m->f_a0 == 0 && tex->m_at_0xc0 == w &&
            tex->m_at_0xc4 == h && tex->m_at_0xcc == fmt)
        {
            if (!tex->m_loaded)
            {
                tex->restore();
                m = *it;
            }
            m->f_a0 = 1;
            result = m;
        }
        ++it;
    }
    if (result)
        return result;
    rglMaterial *m = new rglMaterial[1];
    m->m_name = "";
    m->m_at_0xb8 = "shadow_shader";
    m->textures[0] = rgl_rm.get_free_render_target_texture(w, h, fmt, 1, x, (_D3DMULTISAMPLE_TYPE)0);
    m->textures[0]->m_flags |= 0x20000000;
    m_special_chunks.push_back(m);
    m->index = m_rt_material_index;
    m->f_a4 = -1;
    int next = m_rt_material_index + 1;
    m_rt_material_index = next > 1000 ? 1 : next;
    m_at_0x4c0.push_back(m);
    m->f_a0 = 1;
    return m;
}

void rglResource_manager::update_material_shaders()
{
    for (auto it = m_materials.begin(); it != m_materials.end(); ++it)
    {
        rglMaterial *m = *it;
        m->shader = rgl_rm.get_working_shader(m->m_at_0xb8);
    }
    for (auto it2 = m_at_0x4c0.begin(); it2 != m_at_0x4c0.end(); ++it2)
    {
        rglMaterial *m = *it2;
        m->shader = rgl_rm.get_working_shader(m->m_at_0xb8);
    }
}

// WBRE_EQUIV _ZN19rglResource_manager18get_skeleton_modelERK9rglString: identical name scan over m_skeleton_models with the rgl_warning fallback returning the first entry; only loop rotation and register allocation differ
rglSkeleton_model *rglResource_manager::get_skeleton_model(rglString const &name)
{
    std::vector<rglSkeleton_model *>::iterator it = m_skeleton_models.begin();
    while (it != m_skeleton_models.end())
    {
        rglSkeleton_model *model = *it;
        ++it;
        if (((rglResource *)model)->m_name.same_as(name))
            return model;
    }
    rgl_warning("get_object failed for skeleton model: %s", name.char_p());
    return *m_skeleton_models.begin();
}

// WBRE_EQUIV _ZN19rglResource_manager15get_sphere_meshEv: identical cache check, physics_sphere copy, inlined bounding-box recompute, centre translate and 2/(max-min) scale; target keeps the mesh in rbx and the scale vector on the stack, ours reloads members slightly differently (register/stack allocation only)
rglMesh *rglResource_manager::get_sphere_mesh()
{
    if (m_sphere_mesh)
        return m_sphere_mesh;

    {
        rglString name("physics_sphere");
        m_sphere_mesh = get_mesh(name)->create_copy();
    }
    m_sphere_mesh->recompute_bounding_box();

    rglMesh_bounds &bounds = m_sphere_mesh->f_394;
    rglTrueVec3 center = {-(bounds.a.x + bounds.b.x) * 0.5f, -(bounds.a.y + bounds.b.y) * 0.5f,
                          -(bounds.a.z + bounds.b.z) * 0.5f};
    m_sphere_mesh->translate_vertices(center);

    rglVec3 scale = {2.0f / (bounds.b.x - bounds.a.x), 2.0f / (bounds.b.y - bounds.a.y),
                     2.0f / (bounds.b.z - bounds.a.z)};
    m_sphere_mesh->scale_vertices(scale, false, 1.0f);
    return m_sphere_mesh;
}

// WBRE_EQUIV _ZN19rglResource_manager24get_detailed_sphere_meshEv: byte-for-byte the same body as get_sphere_mesh
// apart from the resource name; same seed stores, base-mesh walk, branchy (ucomiss/jbe) min/max, centre translate and
// 2/(max-min) scale, but GCC 5.4 here keeps the running min in xmm6 and if-converts the store (the target reloads it
// from memory), plus a 16-byte larger frame -- register allocation/loop codegen only, identical ucomiss predicates
rglMesh *rglResource_manager::get_detailed_sphere_mesh()
{
    if (m_sphere_mesh)
        return m_sphere_mesh;

    {
        rglString name("physics_sphere_detailed");
        m_sphere_mesh = get_mesh(name)->create_copy();
    }
    m_sphere_mesh->recompute_bounding_box();

    rglMesh_bounds &bounds = m_sphere_mesh->f_394;
    rglTrueVec3 center = {-(bounds.a.x + bounds.b.x) * 0.5f, -(bounds.a.y + bounds.b.y) * 0.5f,
                          -(bounds.a.z + bounds.b.z) * 0.5f};
    m_sphere_mesh->translate_vertices(center);

    rglVec3 scale = {2.0f / (bounds.b.x - bounds.a.x), 2.0f / (bounds.b.y - bounds.a.y),
                     2.0f / (bounds.b.z - bounds.a.z)};
    m_sphere_mesh->scale_vertices(scale, false, 1.0f);
    return m_sphere_mesh;
}

// The two other physics primitives: same shape as the sphere pair (cached in
// the 0x5e8 slot, bounding volume recomputed over the copied mesh, recentred on
// the origin and normalised to a unit extent), only the resource name differs.
// WBRE_EQUIV _ZN19rglResource_manager26get_detailed_cylinder_meshEv: identical operations (cache check, physics_cylinder_detailed copy, inlined bounding-volume recompute with the same seeds/base-mesh walk/branchy min-max/centre-radius, centre translate, 2/2/1 extent scale); only codegen differs -- GCC emits mulss-then-negate for -(a+b)*0.5 (target: negate then mul), zero-initialises the scale temporary and keeps the loop counter/registers differently
rglMesh *rglResource_manager::get_detailed_cylinder_mesh()
{
    if (m_at_0x5e8)
        return m_at_0x5e8;

    {
        rglString name("physics_cylinder_detailed");
        m_at_0x5e8 = get_mesh(name)->create_copy();
    }
    m_at_0x5e8->recompute_bounding_box();

    rglMesh_bounds &bounds = m_at_0x5e8->f_394;
    rglTrueVec3 center = {-(bounds.a.x + bounds.b.x) * 0.5f, -(bounds.a.y + bounds.b.y) * 0.5f,
                          -(bounds.a.z + bounds.b.z) * 0.5f};
    m_at_0x5e8->translate_vertices(center);

    rglVec3 scale = {2.0f / (bounds.b.x - bounds.a.x), 2.0f / (bounds.b.y - bounds.a.y),
                     1.0f / (bounds.b.z - bounds.a.z)};
    m_at_0x5e8->scale_vertices(scale, false, 1.0f);
    return m_at_0x5e8;
}

// WBRE_EQUIV _ZN19rglResource_manager16get_capsule_meshEv: byte-for-byte the same body as get_detailed_cylinder_mesh apart from the resource name (physics_capsule); identical operations, only register allocation, negate/multiply order and the scale temporary's zero-init differ
rglMesh *rglResource_manager::get_capsule_mesh()
{
    if (m_at_0x5e8)
        return m_at_0x5e8;

    {
        rglString name("physics_capsule");
        m_at_0x5e8 = get_mesh(name)->create_copy();
    }
    m_at_0x5e8->recompute_bounding_box();

    rglMesh_bounds &bounds = m_at_0x5e8->f_394;
    rglTrueVec3 center = {-(bounds.a.x + bounds.b.x) * 0.5f, -(bounds.a.y + bounds.b.y) * 0.5f,
                          -(bounds.a.z + bounds.b.z) * 0.5f};
    m_at_0x5e8->translate_vertices(center);

    rglVec3 scale = {2.0f / (bounds.b.x - bounds.a.x), 2.0f / (bounds.b.y - bounds.a.y),
                     1.0f / (bounds.b.z - bounds.a.z)};
    m_at_0x5e8->scale_vertices(scale, false, 1.0f);
    return m_at_0x5e8;
}

// The engine's "find by name" idiom: the found pointer is tested before the end of the list, and the
// .dds/.jpg/.tga suffixes are retried in order before the warning + cursor fallback.
// WBRE_EQUIV _ZN19rglResource_manager11get_textureERK9rglStringb: identical four rotated same_as scans over the texture
// vector (elided .dds init, three operator= retries), same warning + lazy "cursor" fallback and the same EH cleanup
// order; only register allocation (ours keeps the hit in r14, the target recycles the iterator register rbx), the
// temporary rglString stack slots and the cold-block placement differ
rglTexture *rglResource_manager::get_texture(rglString const &name, bool warn)
{
    rglTexture *r = 0;
    std::vector<rglTexture *>::iterator it;
    rglString t = name + rglString(".dds");

    it = m_rt_textures.begin();
    while (r == 0 && it != m_rt_textures.end())
    {
        if ((*it)->m_name.same_as(t))
            r = *it;
        ++it;
    }

    if (r == 0)
    {
        t = name;
        it = m_rt_textures.begin();
        while (r == 0 && it != m_rt_textures.end())
        {
            if ((*it)->m_name.same_as(t))
                r = *it;
            ++it;
        }

        if (r == 0)
        {
            t = name + rglString(".jpg");
            it = m_rt_textures.begin();
            while (r == 0 && it != m_rt_textures.end())
            {
                if ((*it)->m_name.same_as(t))
                    r = *it;
                ++it;
            }

            if (r == 0)
            {
                t = name + rglString(".tga");
                it = m_rt_textures.begin();
                while (r == 0 && it != m_rt_textures.end())
                {
                    if ((*it)->m_name.same_as(t))
                        r = *it;
                    ++it;
                }

                if (r == 0 && warn)
                {
                    rgl_post_warning_line("get_object failed for texture: %s", name.char_p());
                    if (!m_at_0x5c8)
                    {
                        rglString cursor_name("cursor");
                        m_at_0x5c8 = get_texture(cursor_name, true);
                    }
                    r = (rglTexture *)m_at_0x5c8;
                }
            }
        }
    }
    return r;
}

// WBRE_EQUIV _ZN19rglResource_manager5resetEv: identical teardown -- guarded mesh deletes, the pre-delete lod-mesh clear pass plus the inlined ~rglMeta_mesh pass, material unlinking, list/vector clears, in-memory-file buffer frees, per-name ~rglString loop, member nulls and the three 1-init counters; only register allocation differs (the target keeps `this` in rbx while GCC 5.4 spills it to the stack frame and reuses r12/r13 for the lod cursors)
void rglResource_manager::reset()
{
    if (m_sphere_mesh)
    {
        delete m_sphere_mesh;
        m_sphere_mesh = 0;
    }
    if (m_at_0x5e8)
    {
        delete m_at_0x5e8;
        m_at_0x5e8 = 0;
    }

    m_at_0x744 = 0;
    for (std::vector<rglMeta_mesh *>::iterator it = m_meta_meshes.begin(); it < m_meta_meshes.end(); ++it)
    {
        rglMeta_mesh *meta = *it;
        if (meta->num_lods > 0)
        {
            for (int i = 0; i < meta->num_lods; i++)
                clear_meshes(meta->lods[i]);
        }
        if (*it)
            delete *it;
    }
    m_meta_meshes.clear();

    for (std::vector<rglMesh *>::iterator it = m_at_0x40.begin(); it < m_at_0x40.end(); ++it)
        (*it)->material = 0;
    m_at_0x40.clear();
    m_at_0x58.clear();

    m_special_chunks.clear();

    m_at_0x470 = 1;
    memset(m_mesh_index_in_order, 0, sizeof(m_mesh_index_in_order));

    m_rt_textures.clear();
    m_render_target_textures.clear();
    m_shader_objects.clear();
    m_at_0x4c0.clear();
    m_materials.clear();
    m_bodies.clear();
    m_skeleton_models.clear();
    m_skeleton_anims.clear();
    m_ondemand_textures.clear();
    m_at_0x568.clear();

    for (size_t i = 0; i < m_at_0x778.size(); i++)
    {
        char *p = reinterpret_cast<char *>(m_at_0x778[i]);
        void *q = *(void **)(p + 0xa0);
        if (q)
        {
            delete[] reinterpret_cast<char *>(q);
            *(void **)(p + 0xa0) = 0;
        }
    }
    m_at_0x778.clear();

    for (size_t i = 0; i < m_at_0x790.size(); i++)
    {
        char *p = reinterpret_cast<char *>(m_at_0x790[i]);
        void *q = *(void **)(p + 0xa0);
        if (q)
        {
            delete[] reinterpret_cast<char *>(q);
            *(void **)(p + 0xa0) = 0;
        }
    }
    m_at_0x790.clear();

    m_at_0x10.clear();

    m_at_0x580 = 0;
    m_at_0x588 = 0;
    m_default_material = 0;
    m_ui_font_material = 0;
    m_at_0x5a0 = 0;
    m_ui_font_background_material = 0;
    m_at_0x5b0 = 0;
    m_at_0x5b8 = 0;
    m_at_0x5c0 = 0;
    m_at_0x5c8 = 0;
    m_at_0x5d0 = 0;
    m_fallback_mesh = 0;
    m_sphere_mesh = 0;
    m_at_0x5e8 = 0;
    m_at_0x5f0 = 0;
    m_at_0x5f8 = 0;
    m_at_0x600 = 0;

    m_at_0x0 = 1;
    m_rt_material_index = 1;
    m_at_0x8 = 1;
}

rglResource_manager::rglResource_manager()
{
    m_at_0x608 = 0;
    m_sphere_mesh = 0;
    m_at_0x5e8 = 0;
    reset();
}

rglResource_manager::~rglResource_manager() {}

// The on-demand texture loader's step: takes at most 16 files off the front of
// the queue (the room left in the in-flight list), reads each one into memory
// and hands the buffer to the loading list.
extern rglCritical_section texture_create_critical_section;

// WBRE_EQUIV _ZN19rglResource_manager19texture_loader_stepEv: identical queue trim, backwards per-file load loop,
// critical-section guarded push_back and trailing resize; only the resize() growth branch differs -- the target calls
// the out-of-line weak std::vector<InMemoryFileData*>::_M_default_append (0xe48020) while GCC 5.4 inlines it here
// (1402 vs 1038 bytes), same memory effects.
int rglResource_manager::texture_loader_step()
{
    std::ptrdiff_t queued = m_at_0x778.end() - m_at_0x778.begin();
    int count = (int)queued;
    int processed = count;
    int start = 0;
    size_t keep = 0;
    bool limited = false;

    if (module_ini_options.m_at_0x27c != 0 && m_at_0x744 == 0)
    {
        int room = 16 - (int)(m_at_0x790.end() - m_at_0x790.begin());
        if (room > 15)
            room = 15;
        if (room < 0)
            room = 0;
        limited = count > room;
        if (limited)
        {
            processed = room;
            start = count - room;
            keep = start;
        }
    }

    if (!limited)
    {
        if (queued == 0)
            return count;
        if (m_at_0x744 > 0)
            m_at_0x744--;
        start = 0;
        keep = 0;
    }

    for (int i = count - 1; start <= i; --i)
    {
        InMemoryFileData *file_data = m_at_0x778[i];
        struct _IO_FILE *stream = fcaseopen(file_data->name.char_p(), "rb");
        file_data->is_loaded = 0;
        if (stream == 0)
        {
            rgl_warning("Couldn't load \"%s\"", file_data->name.char_p());
            file_data->data = 0;
            file_data->size = 0;
        }
        else
        {
            fseek(stream, 0, SEEK_END);
            file_data->size = ftell(stream);
            fseek(stream, 0, SEEK_SET);
            file_data->data = 0;
            try
            {
                file_data->data = new char[file_data->size + 1];
                fread(file_data->data, file_data->size, 1, stream);
            }
            catch (...)
            {
                rgl_log << "\nMEMORY ERROR!: InMemoryFileData: allocation failed!\n";
            }
            fclose(stream);
            file_data->is_loaded = 1;
        }

        if (rgl_config.m_at_0xb0 != 0)
            texture_create_critical_section.enter(true);
        m_at_0x790.push_back(file_data);
        if (rgl_config.m_at_0xb0 != 0)
            texture_create_critical_section.leave(true);
    }

    m_at_0x778.resize(keep);
    return processed;
}

// The on-demand texture creator's step: turns the last num_files entries of the
// in-flight list into textures, queues them for the full-loaded list and frees
// the buffers and the queue entries.

// WBRE_EQUIV _ZN19rglResource_manager20texture_creator_stepERKi: identical num clamp (negative/zero/>=count),
// backwards per-file create-and-free loop and trailing resize; only register allocation (target keeps num in r14d
// and branches to a shared cold block, ours uses cmovg) and cold-block placement differ
int rglResource_manager::texture_creator_step(int const &num_files)
{
    if (rgl_config.m_at_0xb0 != 0)
        texture_create_critical_section.enter(true);

    int count = (int)(m_at_0x790.end() - m_at_0x790.begin());
    int num = num_files;
    if (num < 0)
        num = count;
    else
    {
        if (num == 0)
            num = 8;
        if (num >= count)
            num = count;
    }
    int keep = count - num;

    for (int i = count - 1; i >= keep; --i)
    {
        InMemoryFileData *file_data = m_at_0x790[i];
        rglTexture *texture = file_data->owner;
        int level = get_texture_degradation_level(texture->m_at_0xb0);
        if ((texture->m_flags & 2) != 0)
            level = 0;
        if (file_data->data != 0)
            rgl_gc.d3dx_create_texture_from_memory(file_data->data, file_data->size, 0xffffffff, 0xffffffff,
                                                   0xfffffffd, 0, (_D3DFORMAT)0, (_D3DPOOL)1, 0x80004, level,
                                                   0, 0, 0, (int *)&texture->m_cur_handle);
        texture = file_data->owner;
        texture->m_type = 2;
        rgl_rm.m_full_loaded_textures.push_back(texture);
        if (file_data->data != 0)
            delete[] (char *)file_data->data;
        file_data->data = 0;
        delete file_data;
    }

    m_at_0x790.resize(keep);

    if (rgl_config.m_at_0xb0 != 0)
        texture_create_critical_section.leave(true);

    return num;
}

// Files the mesh list's "<name>.lod1".."<name>.lod4" entries into lods[1..4]; the
// plain "<name>" entries (and anything that only starts with the name) go to
// lods[0]. Missing lower levels are then copied down from the level above.
// WBRE_EQUIV _ZN19rglResource_manager18get_meta_mesh_lodsERK9rglStringP11rglMesh_lod: same prefix/lod-suffix scan,
// per-level push_back, count update and copy-down loop; the target calls the out-of-line weak
// vector<rglMesh*>::_M_default_append for the copy-down resize while GCC 5.4 inlines it here (1122 vs 871 bytes)
unsigned int rglResource_manager::get_meta_mesh_lods(rglString const &name, rglMesh_lod *lods)
{
    unsigned int count = 0;
    rglString unused;
    int length = name.length;

    for (std::vector<rglMesh *>::iterator it = m_at_0x40.begin(); it != m_at_0x40.end(); ++it)
    {
        if (!(*it)->m_name.begins_with(name))
            continue;

        int level = 0;
        if (length != (*it)->m_name.length)
        {
            if ((*it)->m_name[length] != '.')
            {
                for (int i = length; i < (*it)->m_name.length; ++i)
                    (*it)->m_name[i];
                continue;
            }
            if ((*it)->m_name.length > length + 4)
            {
                if (((*it)->m_name[length + 1] == 'l' || (*it)->m_name[length + 1] == 'L') &&
                    ((*it)->m_name[length + 2] == 'o' || (*it)->m_name[length + 2] == 'O') &&
                    ((*it)->m_name[length + 3] == 'd' || (*it)->m_name[length + 3] == 'D'))
                {
                    if ((*it)->m_name[length + 4] == '4')
                        level = 4;
                    else if ((*it)->m_name[length + 4] == '3')
                        level = 3;
                    else if ((*it)->m_name[length + 4] == '2')
                        level = 2;
                    else if ((*it)->m_name[length + 4] == '1')
                        level = 1;
                }
            }
        }

        lods[level].meshes.push_back(*it);
        if (level + 1 > count)
            count = level + 1;
    }

    if (count > 2)
    {
        for (int k = 1; k < count - 1; k++)
        {
            if (lods[k].meshes.size() == 0 && lods[k - 1].meshes.size() > 0)
            {
                lods[k].meshes.resize(lods[k - 1].meshes.size());
                for (unsigned int j = 0; j < lods[k - 1].meshes.size(); j++)
                    lods[k].meshes[j] = lods[k - 1].meshes[j];
            }
        }
    }

    return count;
}
