// Reconstructed rglResource_manager member functions.

#include <utility>

#include "rgl_resource_manager.h"

void rglResource_manager::add_full_loaded_texture(rglTexture *texture)
{
    m_full_loaded_textures.emplace_back(std::move(texture));
}
