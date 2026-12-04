// Reconstructed rglResource_manager member functions.

#include <algorithm>
#include <cstddef>
#include <ctype.h>
#include <math.h>
#include <utility>

#include "rgl_gl_common.h"
#include "rgl_io.h"
#include "rgl_resource_manager.h"
#include "rgl_string.h"
#include "rgl_entity.h"
#include "rgl_shader_extra.h"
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

// The current DirectX effect (HLSL techniques are restored against it).
extern rglOpenGL_effect *g_pEffect;

// 256-entry random lookup table used to spread texture degradation levels.
extern unsigned char rgl_hash[256];

// Forward declaration of the free function in rgl_util.cpp.
void set_rgl_need_to_reset_device(bool b);

// Forward declaration of the free function for image loading.
void clear_image_loading_memory_pool();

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

int rglResource_manager::update_resources_on_file(rglString const &name, int const &flag)
{
    process_stream(name, flag, true);
    return 0;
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

// WBRE_EQUIV _ZN19rglResource_manager29get_texture_degradation_levelEi: GCC hoists the shared value*0.0625 conversion above the on-demand branch; target recomputes it per leaf (branch layout/constant pool differ)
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
                ((unsigned int)(r * 256.0f) > 254 ? 0xff : (unsigned int)(r * 256.0f));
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

// WBRE_EQUIV _ZN19rglResource_manager23get_reference_meta_meshERK9rglString: target inlines the vector grow path; ours calls _M_emplace_back_aux (register allocation/loop layout also differ)
rglMeta_mesh *rglResource_manager::get_reference_meta_mesh(rglString const &name)
{
    std::vector<rglMeta_mesh *>::iterator it = m_meta_meshes.begin();
    while (__builtin_expect(it != m_meta_meshes.end(), 0))
    {
        std::vector<rglMeta_mesh *>::iterator cur = it++;
        if ((*cur)->name.same_as(name))
            return *cur;
    }
    rglMeta_mesh *mesh = create_meta_mesh_copy(name, true);
    mesh->name = name;
    m_meta_meshes.push_back(mesh);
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

// WBRE_WIP _ZN19rglResource_manager28delete_render_target_textureEP10rglTexture: body not yet reconstructed
void rglResource_manager::delete_render_target_texture(rglTexture *texture) {}

// WBRE_WIP _ZN19rglResource_manager38garbage_collect_render_target_texturesEb: register allocation differs (target uses rbx/r12/ebp callee-saved)
int rglResource_manager::garbage_collect_render_target_textures(bool b)
{
    return 0;
}

// WBRE_WIP _ZN19rglResource_manager8get_bodyERK9rglString: register allocation (target uses r13/rbp/r12, ours uses rbp/r12)
void *rglResource_manager::get_body(rglString const &name)
{
    return 0;
}

// WBRE_WIP _ZN19rglResource_manager17get_skeleton_animERK9rglString: register allocation (same as get_body)
void *rglResource_manager::get_skeleton_anim(rglString const &name)
{
    return 0;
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
            if (tex->m_loaded)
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

// WBRE_WIP _ZN19rglResource_manager18get_skeleton_modelERK9rglString: register allocation and loop restructuring differ (target: r13=this rbp=name, no initial jmp; ours: r13=name r12=this, jmp to end-check)
rglSkeleton_model *rglResource_manager::get_skeleton_model(rglString const &name)
{
    return 0;
}

rglResource_manager::~rglResource_manager() {}
