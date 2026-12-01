// Reconstructed rglResource_manager: the resource cache. The layout is pinned
// to the disassembly (full-loaded-texture pointer vector at 0x760); everything
// else is pad. Only the methods that touch these members are reconstructed.

#ifndef WBRE_RGL_RESOURCE_MANAGER_H
#define WBRE_RGL_RESOURCE_MANAGER_H

#include <vector>

class rglTexture;

class rglResource_manager
{
  public:
    void add_full_loaded_texture(rglTexture *texture);
    void return_render_target_texture(rglTexture *texture);
    void return_depth_stencil_surface(rglTexture *texture);

  private:
    char pad_[0x760];                                 // 0x00
    std::vector<rglTexture *> m_full_loaded_textures; // 0x760
};

// The global resource manager; cleanup() returns textures to it.
extern rglResource_manager rgl_rm;

#endif
