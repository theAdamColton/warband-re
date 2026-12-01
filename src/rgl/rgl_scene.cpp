// Reconstructed rglScene member functions.

#include "rgl_scene.h"

#include "rgl_entity.h"

void rglScene::add_existing_entity(rglEntity *entity)
{
    if (entity != 0)
    {
        entity->m_index = m_entity_count;
        m_entity_count++;
        m_entities.push_back(entity);
        entity->m_scene = this;
    }
}
