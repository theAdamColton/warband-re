// Reconstructed rglResource_manager: the resource cache. The layout is pinned
// to the disassembly; m_mesh_index_in_order is a 256-entry int table at 0x70
// indexed by first character, and m_shader_objects is a pointer vector at 0x4a8.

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
    int get_first_mesh_index_in_order(char const &c);
    void init_shaders();

  private:
    void update_material_shaders();
    void process_stream(rglString const &name, int flag, bool b);
    rglTexture *get_free_render_target_texture(int w, int h, _D3DFORMAT fmt, int a, int b,
                                               _D3DMULTISAMPLE_TYPE ms);

    char pad_[0x70];                                  // 0x00
    int m_mesh_index_in_order[256];                   // 0x70
    char pad_470[0x4a8 - 0x70 - 256 * 4];             // 0x470
    std::vector<void *> m_shader_objects;             // 0x4a8 (24 bytes, ends 0x4c0)
    char pad_4c0[0x760 - 0x4c0];                      // 0x4c0
    std::vector<rglTexture *> m_full_loaded_textures; // 0x760
};

// The global resource manager; cleanup() returns textures to it.
extern rglResource_manager rgl_rm;

#endif
