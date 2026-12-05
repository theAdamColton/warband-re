// Reconstructed rglScene member functions.

#include "rgl_scene.h"

#include <algorithm>

#include "rgl_body_part.h"
#include "rgl_entity.h"
#include "rgl_gl_common.h"
#include "rgl_light.h"
#include "rgl_particle_system.h"
#include "rgl_physics_manager.h"

// The entity's grid-cell occupancy list: the entity stores nodes that point at
// the per-cell entries kept in the rglScene_map cells at 0x48.
struct rglScene_cell_entry
{
    rglScene_cell_entry *next; // 0x00
    rglScene_cell_entry *prev; // 0x08
};

struct rglScene_entity_cell
{
    rglScene_entity_cell *next; // 0x00
    rglScene_cell_entry *entry; // 0x08
    int row;                    // 0x10
    int col;                    // 0x14
};

struct rglScene_map_view
{
    char pad_0[0x08];
    int rows; // 0x08
    int cols; // 0x0c
    char pad_10[0x28 - 0x10];
    rglScene_entity_cell ***grid; // 0x28
    char pad_30[0x50 - 0x30];
    void *free30; // 0x50
    char pad_58[0x78 - 0x58];
    void *free78; // 0x78
};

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

// Drop the pointer to `entity` from every type-9 (body) entity that moves on it.
// WBRE_EQUIV _ZN8rglScene28reset_move_on_entity_pointerEPK9rglEntity: same two vector walks, same type-9 check and pointer clear; GCC 5.4 emits a redundant null test on the vtable slot (entity_type's inline body is visible in this TU) and uses the opposite loop-exit branch polarity / keeps the element in a register (299 vs 356 bytes)
void rglScene::reset_move_on_entity_pointer(const rglEntity *entity)
{
    for (size_t i = 0; i < m_static_entities.size(); i++)
    {
        rglEntity *e = m_static_entities[i];
        if (!e)
            continue;
        if (e->entity_type() == 9 && e->m_move_on == entity)
            e->m_move_on = 0;
    }
    for (size_t i = 0; i < m_entities.size(); i++)
    {
        rglEntity *e = m_entities[i];
        if (!e)
            continue;
        if (e->entity_type() == 9 && e->m_move_on == entity)
            e->m_move_on = 0;
    }
}

// Take a static entity out of the scene; the caller keeps ownership.
void rglScene::remove_entity_without_delete(rglEntity *entity)
{
    std::vector<rglEntity *>::iterator it =
        std::remove(m_static_entities.begin(), m_static_entities.end(), entity);
    m_static_entities.erase(it, m_static_entities.end());
}

// WBRE_EQUIV _ZN8rglScene32remove_finished_particle_systemsEv: logic identical; target's particle-count zero test is count*0x8f5c28f5c28f5c29 (count is odd-multiplied, equivalent to count!=0); GCC emits different loop rotation/codegen
void rglScene::remove_finished_particle_systems()
{
    int count = m_particle_systems.size();
    m_particle_system_count = count;
    for (int i = 0; i < count; i++)
    {
        rglParticle_system *ps = m_particle_systems[i];
        if (ps->m_0x1b0 > 0 || ((ps->m_data_end - ps->m_data) >> 2) != 0)
            continue;
        count--;
        std::swap(m_particle_systems[i], m_particle_systems[count]);
        m_particle_system_count = count;
    }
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

// WBRE_EQUIV _ZN8rglScene9do_removeEj: same static/dynamic search, grid-cell unlink, physics removal and chained removal; GCC lays out the two search loops and iterator temporaries differently (785 vs 787 bytes)
void rglScene::do_remove(unsigned int index)
{
    for (;;)
    {
        rglEntity *entity = 0;
        bool is_static = false;
        std::vector<rglEntity *>::iterator static_it;

        for (std::vector<rglEntity *>::iterator it = m_static_entities.begin(); it < m_static_entities.end();
             ++it)
        {
            if ((*it)->m_index == index)
            {
                entity = *it;
                static_it = it;
                is_static = true;
                break;
            }
        }

        if (is_static)
        {
            if (entity == (rglEntity *)m_at_0xc0)
                m_at_0xc0 = 0;
            for (std::vector<rglEntity *>::iterator it = m_visible_entities.begin();
                 it < m_visible_entities.end(); ++it)
            {
                if ((*it)->m_index == index)
                {
                    m_visible_entities.erase(it);
                    break;
                }
            }
            if (entity == (rglEntity *)m_at_0xd0)
                m_at_0xd0 = 0;
        }
        else
        {
            for (std::vector<rglEntity *>::iterator it = m_entities.begin(); it < m_entities.end(); ++it)
            {
                if ((*it)->m_index == index)
                {
                    entity = *it;
                    static_it = it;
                    break;
                }
            }
            if (!entity)
            {
                rgl_error("unable to remove entity %d \n", index);
                return;
            }
        }

        if (entity->body_parts.size() != 0 && (entity->body_parts[0]->flags & 0x40000) != 0)
            reset_move_on_entity_pointer(entity);

        rglEntity *next = (rglEntity *)entity->m_at_0x190;
        if (next)
            entity->m_at_0x190 = 0;

        if (is_static)
        {
            if (entity->physics_entity)
            {
                rgl_physics_manager.remove_entity((hkpEntity *)entity->physics_entity);
                entity->physics_entity = 0;
            }

            rglScene_entity_cell *cell = (rglScene_entity_cell *)*(void **)((char *)entity + 0x20);
            if (cell)
            {
                rglScene_map_view *map = (rglScene_map_view *)this;
                rglScene_entity_cell *node = cell;
                do
                {
                    rglScene_cell_entry *entry = node->entry;
                    rglScene_cell_entry *prev = entry->prev;
                    rglScene_cell_entry *entry_next = entry->next;
                    if (prev)
                    {
                        prev->next = entry_next;
                        if (entry_next)
                            entry_next->prev = prev;
                    }
                    else
                    {
                        char *grid_cell = (char *)map->grid[node->row] + node->col * 0x50;
                        *(rglScene_cell_entry **)(grid_cell + 0x48) = entry_next;
                        if (entry_next)
                            entry_next->prev = 0;
                    }
                    entry->next = (rglScene_cell_entry *)map->free30;
                    map->free30 = entry;
                    node = node->next;
                } while (node);

                *(void **)((char *)entity + 0x20) = 0;
                node = cell;
                while (node->next)
                    node = node->next;
                node->next = (rglScene_entity_cell *)map->free78;
                map->free78 = cell;
            }

            delete entity;
            m_static_entities.erase(static_it);
        }
        else
        {
            if (entity->physics_entity && rgl_physics_manager.f_30 != 0)
            {
                rgl_physics_manager.remove_entity((hkpEntity *)entity->physics_entity);
                entity->physics_entity = 0;
            }
            delete entity;
            m_entities.erase(static_it);
        }

        if (!next)
            return;
        index = next->m_index;
    }
}

rglEntity *rglScene::add_entity(int type)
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
    return e;
}
