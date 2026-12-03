// Reconstructed rglScene member functions.

#include "rgl_scene.h"

#include <algorithm>

#include "rgl_entity.h"
#include "rgl_particle_system.h"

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

// Take a static entity out of the scene; the caller keeps ownership.
void rglScene::remove_entity_without_delete(rglEntity *entity)
{
    std::vector<rglEntity *>::iterator it =
        std::remove(m_static_entities.begin(), m_static_entities.end(), entity);
    m_static_entities.erase(it, m_static_entities.end());
}

void rglScene::clear_particles()
{
    if (m_particle_systems.size() != 0)
    {
        for (int i = 0; i < m_particle_systems.size(); i++)
        {
            rglParticle_system *ps = m_particle_systems[i];
            if (ps)
            {
                if (ps->m_data)
                    delete ps->m_data;
                delete ps;
            }
        }
        if (m_particle_systems.size() != 0)
            m_particle_systems.clear();
    }
    m_particle_system_count = 0;
}
