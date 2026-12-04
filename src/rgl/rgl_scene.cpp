// Reconstructed rglScene member functions.

#include "rgl_scene.h"

#include <algorithm>

#include "rgl_entity.h"
#include "rgl_gl_common.h"
#include "rgl_light.h"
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

void rglScene::clear_entities_lights_particles()
{
    m_visible_entities.clear();
    for (rglEntity **p = &*m_static_entities.begin(); p < &*m_static_entities.end(); p++)
    {
        (*p)->m_at_0x190 = 0;
        if (*p)
            delete *p;
    }
    m_static_entities.resize(0, 0);
    for (rglEntity **p = &*m_entities.begin(); p < &*m_entities.end(); p++)
    {
        (*p)->m_at_0x190 = 0;
        if (*p)
            delete *p;
    }
    m_entities.resize(0, 0);
    for (int i = 0; i < m_lights.size(); i++)
    {
        rglLight *light = m_lights[i];
        if (light)
            delete light;
    }
    m_lights.resize(0, 0);
    for (int i = 0; i < m_meshes.size(); i++)
    {
        rglMesh *mesh = m_meshes[i];
        if (mesh)
            delete mesh;
    }
    m_meshes.resize(0, 0);
    clear_particles();
    m_at_0xc0 = 0;
    m_at_0xd0 = 0;
    m_entity_count = 1;
}

// WBRE_EQUIV _ZN8rglScene24pre_process_for_texturesERK7rglVec3: block layout (empty-vector path via xor+ jmp tail) and cmp operand order in second loop are compiler scheduling choices
int rglScene::pre_process_for_textures(const rglVec3 &pos)
{
    int result = 0;
    if (rgl_config.use_ondemand_textures())
    {
        for (rglEntity **p = &*m_static_entities.begin(); p < &*m_static_entities.end(); p++)
        {
            result += (*p)->pre_process_entity_for_textures(pos);
        }
        for (rglEntity **p = &*m_entities.begin(); p < &*m_entities.end(); p++)
        {
            result += (*p)->pre_process_entity_for_textures(pos);
        }
    }
    return result;
}

// WBRE_EQUIV _ZN8rglScene10add_entityEi: canary check interleaved with m_scene store (instruction scheduling)
void rglScene::add_entity(int type)
{
    rglEntity *e = create_entity(type);
    if (!e)
    {
        rgl_error("Unable to create entity of type id %d.", type);
    }
    e->m_index = m_entity_count;
    m_entity_count++;
    m_entities.push_back(e);
    e->m_scene = this;
}
