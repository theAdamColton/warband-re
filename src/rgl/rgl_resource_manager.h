// Reconstructed rglResource_manager: the resource cache. The layout is pinned
// to the disassembly (full-loaded-texture pointer vector at 0x760); everything
// else is pad. Only the methods that touch these members are reconstructed.

#ifndef WBRE_RGL_RESOURCE_MANAGER_H
#define WBRE_RGL_RESOURCE_MANAGER_H

#include <vector>

#include "rgl_gl_common.h"

class rglTexture;
class rglMesh;
class rglMaterial;
class rglString;
class rglIO_text_stream;

class rglResource_manager
{
  public:
    void add_full_loaded_texture(rglTexture *texture);
    void return_render_target_texture(rglTexture *texture);
    void return_depth_stencil_surface(rglTexture *texture);
    void return_render_target_material(rglMaterial *material);
    void delete_shaders();
    void load_module();
    rglMesh *new_mesh(rglString const &name);
    unsigned long long get_total_rt_memory_usage(rglIO_text_stream &stream);
    void update_shader_quality_Imp();
    int update_resources_on_file(rglString const &name, int const &flag);
    rglTexture *get_free_depth_stencil_surface(int w, int h, _D3DFORMAT fmt, _D3DMULTISAMPLE_TYPE ms);

  private:
    void update_material_shaders();
    void process_stream(rglString const &name, int flag, bool b);
    rglTexture *get_free_render_target_texture(int w, int h, _D3DFORMAT fmt, int a, int b,
                                               _D3DMULTISAMPLE_TYPE ms);

    char pad_[0x760];                                 // 0x00
    std::vector<rglTexture *> m_full_loaded_textures; // 0x760
};

// The global resource manager; cleanup() returns textures to it.
extern rglResource_manager rgl_rm;

#endif
