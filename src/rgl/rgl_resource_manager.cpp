// Reconstructed rglResource_manager member functions.

#include <cstddef>
#include <utility>

#include "rgl_gl_common.h"
#include "rgl_io.h"
#include "rgl_resource_manager.h"
#include "rgl_string.h"
#include "rgl_texture.h"

// Forward declaration of the free function in rgl_util.cpp.
void set_rgl_need_to_reset_device(bool b);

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

void rglResource_manager::delete_shaders() {}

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
