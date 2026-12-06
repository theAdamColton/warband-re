// Reconstructed rglScene member functions.

#include "rgl_scene.h"

#include <algorithm>

#include "rgl_body_part.h"
#include "rgl_camera.h"
#include "rgl_entity.h"
#include "rgl_gl_common.h"
#include "rgl_light.h"
#include "rgl_mesh_ctor.h"
#include "rgl_resource_manager.h"
#include "rgl_particle_system.h"
#include "rgl_physics_manager.h"
#include "rgl_renderer.h"

// The entity's grid-cell occupancy list: the entity stores nodes that point at
// the per-cell entries kept in the rglScene_map cells at 0x48.
struct rglScene_cell_entry
{
    rglScene_cell_entry *next; // 0x00
    rglScene_cell_entry *prev; // 0x08
    rglEntity *entity;         // 0x10
};

// One 0x18-byte slot of a chunk-pool page (the pools store both the cell
// entries and the entity cell records, so the free list is walked generically).
struct rglScene_chunk_node
{
    rglScene_chunk_node *next; // 0x00
    char pad_08[0x10];         // 0x08
};

// One of the grid's chunk pools (at 0x30 and 0x58 of the embedded grid):
// a list of pages of page_size entries plus the free-list head.
struct rglScene_chunk_pool
{
    std::list<void *> pages; // 0x00
    int page_size;           // 0x18
    void *free;              // 0x20
};

// One 0x50-byte grid cell; only the entity bucket at 0x48 is reached here.
struct rglScene_grid_cell
{
    char pad_00[0x48];
    rglScene_cell_entry *m_entities; // 0x48
};

// Pops one entry off a grid chunk pool, carving (and self-linking) a fresh
// page of page_size entries when the free list is empty.
static void *rglScene_pop_chunk(rglScene_chunk_pool *pool)
{
    rglScene_chunk_node *v;
    if (pool->free)
    {
        v = (rglScene_chunk_node *)pool->free;
    }
    else
    {
        rglScene_chunk_node *block = new rglScene_chunk_node[pool->page_size];
        pool->pages.push_back(block);
        for (int i = 0; i < pool->page_size - 1; i++)
            block[i].next = &block[i + 1];
        v = block;
        block[pool->page_size - 1].next = 0;
    }
    pool->free = v->next;
    return v;
}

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
    int grid_dim[2]; // 0x08 grid rows / columns
    rglVec2 min;     // 0x10 grid lower bound
    char pad_18[0x20 - 0x18];
    rglVec2 cell_size;            // 0x20 grid cell size
    rglScene_entity_cell ***grid; // 0x28 row array, cell stride 0x50
    rglScene_chunk_pool pool30;   // 0x30 entry pool
    rglScene_chunk_pool pool58;   // 0x58 cell-record pool
};

// Attach a freshly created tree entity of `type` to the scene.
// WBRE_EQUIV _ZN8rglScene19add_new_tree_entityEi: identical logic (index assignment, both vector pushes, scene back-pointer, lod flag or); only register allocation differs -- the target keeps the vector _M_finish in rdx and the entity in rax across the second push_back tail while GCC 5.4 swaps them, plus the rgl_config load lands in eax instead of edx
void rglScene::add_new_tree_entity(int type)
{
    rglEntity *entity = create_entity(type);
    if (entity == 0)
        rgl_error("Unable to create entity of type id %d.", type);
    entity->m_index = m_entity_count;
    m_entity_count++;
    m_entities.push_back(entity);
    m_visible_entities.push_back(entity);
    entity->m_scene = this;
    int lod = rgl_config.m_at_0x134;
    if (lod != -1)
        entity->flags |= (lod + 1) << 4;
}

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

// Advances the scene one step: every entity handed in through m_entities is
// started and moved into the static list, then every static entity gets its
// pre_tick/tick pass, and the ones asking for a re-plot have their grid cells
// recomputed from their (fresh) bounding box. Finally the particle systems tick.
// WBRE_EQUIV _ZN8rglScene4tickEf: identical sequence -- start()+append per dynamic entity, the guarded end reset of the dynamic list (vector resize(0)), the pre_tick and tick passes, the per-entity re-plot (cell-entry unlink back to both chunk pools, box_min/box_max -> cell indices, the two-level cell insert), the particle-system tick and remove_finished_particle_systems; only codegen differs (GCC 5.4 rotates the loops, keeps the cell indices in different registers and lays the two chunk-pool page carves out as separate blocks, 1904 vs 2237 bytes)
void rglScene::tick(float dt)
{
    for (rglEntity **it = &*m_entities.begin(); it < &*m_entities.end(); ++it)
    {
        (*it)->start();
        m_static_entities.push_back(*it);
    }
    m_entities.resize(0);

    for (rglEntity **it = &*m_static_entities.begin(); it < &*m_static_entities.end(); ++it)
        (*it)->pre_tick(dt);

    for (rglEntity **it = &*m_static_entities.begin(); it < &*m_static_entities.end(); ++it)
        (*it)->tick(dt);

    for (rglEntity **it = &*m_static_entities.begin(); it < &*m_static_entities.end(); ++it)
    {
        rglEntity *entity = *it;
        if (!entity->re_plot_body())
            continue;

        rglScene_map_view *map = (rglScene_map_view *)this;

        // Drop the cells the entity still occupies: every entry goes back to the
        // 0x30 pool and the entity's own cell list to the 0x58 pool.
        rglScene_entity_cell *cells = *(rglScene_entity_cell **)((char *)entity + 0x20);
        if (cells)
        {
            rglScene_entity_cell *node = cells;
            do
            {
                rglScene_cell_entry *entry = node->entry;
                rglScene_cell_entry *prev = entry->prev;
                rglScene_cell_entry *entry_next = entry->next;
                if (prev)
                {
                    prev->next = entry_next;
                }
                else
                {
                    rglScene_grid_cell *cell =
                        (rglScene_grid_cell *)((char *)map->grid[node->row] + node->col * 0x50);
                    cell->m_entities = entry_next;
                }
                if (entry_next)
                    entry_next->prev = prev;
                entry->next = (rglScene_cell_entry *)map->pool30.free;
                map->pool30.free = entry;
                node = node->next;
            } while (node);

            *(void **)((char *)entity + 0x20) = 0;
            node = cells;
            while (node->next)
                node = node->next;
            node->next = (rglScene_entity_cell *)map->pool58.free;
            map->pool58.free = cells;
        }

        int min_idx[2];
        int max_idx[2];
        rglVec3 *lo = entity->box_min();
        for (int j = 0; j < 2; ++j)
        {
            float f = (lo->v[j] - map->min.v[j]) / map->cell_size.v[j];
            if (f <= 0.0f)
            {
                min_idx[j] = 0;
            }
            else
            {
                int last = map->grid_dim[j] - 1;
                if (f >= (float)last)
                    min_idx[j] = last;
                else
                    min_idx[j] = (int)f + 1;
            }
        }
        rglVec3 *hi = entity->box_max();
        for (int j = 0; j < 2; ++j)
        {
            float f = (hi->v[j] - map->min.v[j]) / map->cell_size.v[j];
            if (f <= 0.0f)
            {
                max_idx[j] = 0;
            }
            else
            {
                int last = map->grid_dim[j] - 1;
                if (f >= (float)last)
                    max_idx[j] = last;
                else
                    max_idx[j] = (int)f + 1;
            }
        }
        if (max_idx[0] < min_idx[0])
            continue;

        for (int x = min_idx[0]; x <= max_idx[0]; ++x)
        {
            for (int y = min_idx[1]; y <= max_idx[1]; ++y)
            {
                rglScene_grid_cell *cell = (rglScene_grid_cell *)((char *)map->grid[x] + y * 0x50);
                rglScene_cell_entry *entry = (rglScene_cell_entry *)rglScene_pop_chunk(&map->pool30);
                entry->entity = entity;
                entry->prev = 0;
                rglScene_cell_entry *head = cell->m_entities;
                entry->next = head;
                if (head)
                    head->prev = entry;
                cell->m_entities = entry;

                rglScene_entity_cell *node = (rglScene_entity_cell *)rglScene_pop_chunk(&map->pool58);
                node->next = *(rglScene_entity_cell **)((char *)entity + 0x20);
                node->entry = entry;
                node->row = x;
                node->col = y;
                *(rglScene_entity_cell **)((char *)entity + 0x20) = node;
            }
        }
    }

    for (rglParticle_system **it = &*m_particle_systems.begin(); it < &*m_particle_systems.end(); ++it)
    {
        rglParticle_system *ps = *it;
        ps->tick(dt, *(rglMatrix_frame const *)((char *)ps + 0x108));
    }

    remove_finished_particle_systems();
}

// WBRE_WIP _ZN8rglScene9do_removeEj: fails fuzz --runs 1500 --seed 0x9e3779b97f4a7c15 (run #757): stop mismatch: target=fault:0xfffebd8000048 vs ours=; was EQUIV: same static/dynamic search, grid-cell unlink, physics removal and chained removal; GCC lays out the two search loops and iterator temporaries differently (785 vs 787 bytes)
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
                    entry->next = (rglScene_cell_entry *)map->pool30.free;
                    map->pool30.free = entry;
                    node = node->next;
                } while (node);

                *(void **)((char *)entity + 0x20) = 0;
                node = cell;
                while (node->next)
                    node = node->next;
                node->next = (rglScene_entity_cell *)map->pool58.free;
                map->pool58.free = cell;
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

// Hands out the next pooled particle system: the m_particle_system_count-th
// entry of the system vector while it lasts, otherwise a freshly allocated and
// fully initialised one appended to the vector. The count advances on every
// call; the field at 0x3ec is copied into each new system's 0x1cc.
// WBRE_EQUIV _ZN8rglScene31get_empty_burst_particle_systemEv: identical pool hand-off, the ~90 field-init stores in the same order, the inlined push_back (fast path plus the _M_emplace_back_aux cold call), the count bump and the return; GCC 5.4 sinks the single ps->rsp stack store (the by-ref argument materialisation) to right after operator new where the target keeps it in rax and stores it only after all the init stores, just before the finish/end load, so one 4-byte store changes position and everything after it shifts.
rglParticle_system *rglScene::get_empty_burst_particle_system()
{
    rglParticle_system *ps = 0;
    if (m_particle_system_count < m_particle_systems.size())
    {
        ps = m_particle_systems[m_particle_system_count];
    }
    else
    {
        ps = new rglParticle_system;
        ps->m_data = 0;
        ps->m_data_end = 0;
        ps->m_at_0x28 = 0;
        ps->m_mesh = 0;
        ps->m_entity = 0;
        ps->f_0x1cc = m_f_0x3ec;
        ps->m_0x104 = 0;
        ps->f_0x198 = 0.0f;
        ps->f_0x19c = 0.0f;
        ps->f_0x1a0 = 1.0f;
        ps->f_0x1a8 = 1.0f;
        ps->f_0x1ac = 0.0f;
        ps->m_0x1b0 = 0;
        ps->m_0x1b4 = 0;
        ps->m_0x1b8 = 0;
        ps->m_0x100 = 0;
        ps->m_148.x = 1.0f;
        ps->m_148.y = 0.0f;
        ps->m_148.z = 0.0f;
        ps->m_158.x = 0.0f;
        ps->m_158.y = 1.0f;
        ps->m_158.z = 0.0f;
        ps->m_168.x = 0.0f;
        ps->m_168.y = 0.0f;
        ps->m_168.z = 1.0f;
        ps->m_178.x = 0.0f;
        ps->m_178.y = 0.0f;
        ps->m_178.z = 0.0f;
        ps->m_108.x = 1.0f;
        ps->m_108.y = 0.0f;
        ps->m_108.z = 0.0f;
        ps->m_118.x = 0.0f;
        ps->m_118.y = 1.0f;
        ps->m_118.z = 0.0f;
        ps->m_128.x = 0.0f;
        ps->m_128.y = 0.0f;
        ps->m_128.z = 1.0f;
        ps->m_138.x = 0.0f;
        ps->m_138.y = 0.0f;
        ps->m_138.z = 0.0f;
        ps->f_0x188 = 0.0f;
        ps->f_0x18c = 0.0f;
        ps->f_0x190 = 0.0f;
        ps->m_flags = 1;
        ps->f_0xb8 = 1.0f;
        ps->f_0xbc = 0.0f;
        ps->f_0xc0 = 0.0f;
        ps->m_u.x = 0.0f;
        ps->m_u.y = 0.0f;
        ps->m_u.z = 1.0f;
        ps->f_0x8c = 0.5f;
        ps->f_0x90 = 0.5f;
        ps->f_0x3c = 0.0f;
        ps->f_0x40 = 1.0f;
        ps->f_0x44 = 1.0f;
        ps->f_0x48 = 0.0f;
        ps->f_0x4c = 0.0f;
        ps->f_0x50 = 1.0f;
        ps->f_0x54 = 1.0f;
        ps->f_0x58 = 1.0f;
        ps->f_0x5c = 0.0f;
        ps->f_0x60 = 1.0f;
        ps->f_0x64 = 1.0f;
        ps->f_0x68 = 1.0f;
        ps->f_0x6c = 0.0f;
        ps->f_0x70 = 1.0f;
        ps->f_0x74 = 1.0f;
        ps->f_0x78 = 1.0f;
        ps->f_0x7c = 0.0f;
        ps->f_0x80 = 1.0f;
        ps->f_0x84 = 1.0f;
        ps->f_0x88 = 1.0f;
        ps->f_0xd8 = 0.0f;
        ps->f_0xdc = 0.0f;
        ps->f_0xe0 = -9.8f;
        ps->f_0xe8 = 1.0f;
        ps->f_0x94 = 1.0f;
        ps->f_0x98 = 1.0f;
        ps->f_0x9c = 0.0f;
        ps->f_0xa0 = 1.0f;
        ps->f_0xa4 = 0.0f;
        ps->f_0xa8 = 0.0f;
        ps->f_0xac = 1.0f;
        ps->f_0xb0 = 0.0f;
        ps->f_0x34 = 0.0f;
        ps->f_0x30 = 1.0f;
        ps->f_0x38 = 0.5f;
        ps->m_at_0x10 = 0;
        ps->m_tag = -1;
        ps->f_0x1c0 = 0;
        ps->f_0x1c4 = 0;
        ps->f_0x1c8 = 0;
        ps->f_ec = 1.0f;
        ps->f_f0 = 1.0f;
        ps->f_f4 = 1.0f;
        m_particle_systems.push_back(ps);
    }
    m_particle_system_count++;
    return ps;
}

// The part of the render context render_in_passes touches: the embedded camera
// at 0xb8 and the four scene vectors copied to 0x1fc..0x218.
// An 8-byte field the compiler may place at a 4-byte-aligned offset, so the
// view lands exactly on the target's 0x1fc.
typedef unsigned long long wbre_u64_a4 __attribute__((aligned(4)));

struct rglRender_context_view
{
    char pad_0[0xb8];
    rglCamera camera;            // 0xb8 embedded camera
    char pad_dc[0x1fc - 0x1d8];  // 0xdc (rest of the camera)
    wbre_u64_a4 m_at_0x1fc;      // 0x1fc
    wbre_u64_a4 m_at_0x204;      // 0x204
    wbre_u64_a4 m_at_0x20c;      // 0x20c
    wbre_u64_a4 m_at_0x214;      // 0x214
    char pad_21c[0x270 - 0x21c]; // 0x21c
    rglScene *m_scene;           // 0x270
};

// Draws every entity of the scene whose index falls in `pass` out of
// num_passes:
// WBRE_EQUIV _ZN8rglScene16render_in_passesEP17rglRender_contextii: identical two-list walk, index % num_passes gate, world-space transform, per-plane distance tree and the entity->render virtual; only codegen differs -- the target keeps the entity pointer in rdi and folds the plane loop into one rotated block (895B) while GCC 5.4 keeps it in r15 and splits the preheader spills differently (851B) the entity's f_f4 is transformed into world space and tested
// against the camera's clip planes by its bounding radius; the survivors are
// rendered through their virtual render().
void rglScene::render_in_passes(rglRender_context *ctx, int pass, int num_passes)
{
    rglRender_context_view *view = (rglRender_context_view *)ctx;
    rglCamera &camera = view->camera;

    m_at_0xd8 = 0;
    view->m_scene = this;
    view->m_at_0x204 = m_at_0xa8;
    view->m_at_0x1fc = m_at_0xa0;
    view->m_at_0x214 = m_at_0xb8;
    view->m_at_0x20c = m_at_0xb0;
    camera.compute_clip_planes();
    rgl_renderer.add_render_context_to_this_frame(ctx);

    rglRender_prerequisites prereqs;
    prereqs.m_picked = false;

    auto render_list = [&](std::vector<rglEntity *> &entities)
    {
        for (rglEntity **p = &*entities.begin(); p < &*entities.end(); p++)
        {
            rglEntity *entity = *p;
            if (entity->m_index % num_passes != pass)
                continue;
            rglVec3 pos = entity->initial_frame.transform_to_parent(entity->f_f4);
            float radius = *entity->radius();
            bool inside = true;
            for (int i = 0; i < camera.nplanes; i++)
            {
                const rglPlane &plane = camera.planes[i];
                float dx = pos.x - plane.pos.x;
                float dy = pos.y - plane.pos.y;
                float dz = pos.z - plane.pos.z;
                float dist = (dy * plane.normal.y) + (dx * plane.normal.x) + (dz * plane.normal.z);
                if (-radius > dist)
                {
                    inside = false;
                    break;
                }
            }
            if (inside)
                entity->render(ctx, prereqs);
        }
    };
    render_list(m_static_entities);
    render_list(m_entities);
}

// Returns an existing scene mesh drawn with `material` that still has room for
// more particle corners (fewer than 16000 face corners), creating and caching
// a fresh one otherwise. A null material means the resource manager's
// "default" material.
// WBRE_EQUIV _ZN8rglScene31get_particle_mesh_with_materialEP11rglMaterial: identical default-material path (instruction-for-instruction), search predicate (material match plus the face-corner count /72 < 16000 modular-reciprocal compare), mesh construction store set, the three post-construction writes (material, vertex_data_id, f_2c4) and the vector push_back; only codegen differs -- GCC 5.4 rotates the counted search loop (adding a zero-trip guard and an index-increment-first layout) where the target keeps a top-tested count-vs-index loop, and inlines the vector growth with a reordered overflow branch and a different cold-path layout (1841 vs 1854 bytes)
rglMesh *rglScene::get_particle_mesh_with_material(rglMaterial *material)
{
    if (material == 0)
        material = rgl_rm.get_default_material();
    for (size_t i = 0; i < m_meshes.size(); ++i)
    {
        rglMesh *mesh = m_meshes[i];
        rglCorner const *const cb = &*mesh->face_corners.begin();
        rglCorner const *const ce = &*mesh->face_corners.end();
        long long cspan = (long long)ce - (long long)cb;
        if (mesh->material == material &&
            (unsigned long long)((cspan >> 3) * 0x8e38e38e38e38e39LL) <= 0x3e7fULL)
            return mesh;
    }
    rglMesh *mesh = new rglMesh();
    mesh->material = material;
    mesh->vertex_data_id = 1;
    mesh->f_2c4 = 1;
    m_meshes.push_back(mesh);
    return mesh;
}

// The entity types this scene creates. Their constructors are not visible in
// this translation unit and the base class here is larger than the binary's, so
// the freshly allocated storage is written out field by field through a raw
// view of it.

// Base rglEntity storage (0x198 bytes).
struct rglEntity_new
{
    void *vtable;                  // 0x000
    void *m_scene;                 // 0x008 scene back-pointer
    int m_index;                   // 0x010 within the scene
    int owner_no;                  // 0x014
    int owner_type;                // 0x018
    char pad_01c[4];               // 0x01c
    unsigned long long f_020;      // 0x020
    rglMatrix_frame current_frame; // 0x028
    rglMatrix_frame initial_frame; // 0x068
    void *f_a8;                    // 0x0a8 collision shape
    rglVec3 m_box_min;             // 0x0b0
    rglVec3 m_box_max;             // 0x0c0
    float f_d0;                    // 0x0d0 scales the sun frame's up axis
    rglVec3 f_d4;                  // 0x0d4
    rglVec3 f_e4;                  // 0x0e4
    rglVec3 f_f4;                  // 0x0f4
    float m_radius;                // 0x104
    void *meta_meshes[3];          // 0x108 std::vector<rglMeta_mesh *>
    void *meshes[3];               // 0x120 std::vector<rglMesh *>
    void *body_parts[3];           // 0x138 std::vector<rglBody_part *>
    void *physics_entity;          // 0x150
    unsigned char f_158;           // 0x158
    unsigned char f_159;           // 0x159
    char pad_15a[6];               // 0x15a
    void *f_160;                   // 0x160
    void *f_168;                   // 0x168
    unsigned char f_170;           // 0x170
    unsigned char f_171;           // 0x171
    unsigned char f_172;           // 0x172
    char pad_173;                  // 0x173
    float lod_quality;             // 0x174
    int flags;                     // 0x178
    float m_scale[3];              // 0x17c
    char pad_188[8];               // 0x188
    void *m_at_0x190;              // 0x190
}; // 0x198
static_assert(sizeof(rglEntity_new) == 0x198, "rglEntity_new layout");

// rglStrategic_entity storage (0x340 bytes): the base storage plus the type-9
// fields.
struct rglStrategic_entity_new : rglEntity_new
{
    int f_198;                   // 0x198
    int f_19c;                   // 0x19c
    int f_1a0;                   // 0x1a0
    int f_1a4;                   // 0x1a4
    void *m_move_on;             // 0x1a8
    int f_1b0;                   // 0x1b0
    int f_1b4;                   // 0x1b4
    int f_1b8;                   // 0x1b8
    char pad_1bc[4];             // 0x1bc
    unsigned long long f_1c0;    // 0x1c0 creation time
    int f_1c8;                   // 0x1c8
    char pad_1cc[4];             // 0x1cc
    unsigned long long f_1d0;    // 0x1d0 last update time
    int f_1d8;                   // 0x1d8
    char pad_1dc[0x2dc - 0x1dc]; // 0x1dc
    int f_2dc;                   // 0x2dc
    float f_2e0;                 // 0x2e0
    char pad_2e4[12];            // 0x2e4
    void *f_2f0;                 // 0x2f0 render-target material
    void *f_2f8;                 // 0x2f8
    void *f_300;                 // 0x300
    float f_308;                 // 0x308
    int f_30c;                   // 0x30c
    unsigned long long f_310;    // 0x310
    void *m_particle_systems[3]; // 0x318 std::vector<rglParticle_system *>
    int f_330;                   // 0x330
    char pad_334[4];             // 0x334
    void *body;                  // 0x338 the skeleton
}; // 0x340
static_assert(sizeof(rglStrategic_entity_new) == 0x340, "rglStrategic_entity_new layout");
// vtables of the four entity classes, tagged into the fresh storage
static const unsigned long k_rglEntity_vtable = 0x141a778UL;
static const unsigned long k_rglMesh_entity_vtable = 0x1419b88UL;
static const unsigned long k_rglStatic_entity_vtable = 0x141a050UL;
static const unsigned long k_rglStrategic_entity_vtable = 0x1419c98UL;

extern unsigned long rgl_cur_msec[5]; // per timer type

// The base part of the construction: the same stores in every branch.
static inline void rglEntity_new_init(rglEntity_new *e)
{
    e->m_radius = 0;
    e->f_d4.x = 0;
    e->f_d4.y = 0;
    e->f_d4.z = 0;
    e->f_e4.x = 0;
    e->f_e4.y = 0;
    e->f_e4.z = 0;
    e->f_f4.x = 0;
    e->f_f4.y = 0;
    e->f_f4.z = 0;
    e->meta_meshes[0] = 0;
    e->meta_meshes[1] = 0;
    e->meta_meshes[2] = 0;
    e->meshes[0] = 0;
    e->meshes[1] = 0;
    e->meshes[2] = 0;
    e->body_parts[0] = 0;
    e->body_parts[1] = 0;
    e->body_parts[2] = 0;
    e->f_020 = 0;
    e->f_a8 = 0;
    e->flags = 0;
    e->f_170 = 1;
    e->m_scene = 0;
    e->f_d0 = 0.01f;
    e->owner_no = -1;
    e->owner_type = 0;
    e->f_160 = 0;
    e->f_168 = 0;
    e->f_171 = 0;
    e->f_172 = 0;
    e->lod_quality = 1.0f;
    e->m_scale[0] = 1.0f;
    e->m_scale[1] = 1.0f;
    e->m_scale[2] = 1.0f;
    e->physics_entity = 0;
    e->f_158 = 0;
    e->f_159 = 0;
    e->m_at_0x190 = 0;
}

// Creates a scene entity of `type`: 0 plain, 1 mesh, 5 static, 9 strategic
// (skeleton, particle systems and body); any other type yields a null entity.
rglEntity *rglScene::create_entity(int type)
{
    if (type == 0)
    {
        rglEntity_new *e = (rglEntity_new *)::operator new(0x198);
        e->vtable = (void *)k_rglEntity_vtable;
        rglEntity_new_init(e);
        return (rglEntity *)e;
    }
    else if (type == 1)
    {
        rglEntity_new *e = (rglEntity_new *)::operator new(0x198);
        rglEntity_new_init(e);
        e->vtable = (void *)k_rglMesh_entity_vtable;
        return (rglEntity *)e;
    }
    else if (type == 5)
    {
        rglEntity_new *e = (rglEntity_new *)::operator new(0x198);
        rglEntity_new_init(e);
        e->vtable = (void *)k_rglStatic_entity_vtable;
        return (rglEntity *)e;
    }
    else
    {
        rglEntity_new *e = 0;
        if (type == 9)
        {
            rglStrategic_entity_new *s = (rglStrategic_entity_new *)::operator new(0x340);
            rglEntity_new_init(s);
            s->vtable = (void *)k_rglStrategic_entity_vtable;
            s->f_1b8 = 0;
            s->f_1c0 = rgl_cur_msec[0];
            s->f_1c8 = 0;
            s->f_1d0 = rgl_cur_msec[0];
            s->m_particle_systems[0] = 0;
            s->m_particle_systems[1] = 0;
            s->m_particle_systems[2] = 0;
            s->f_1b0 = 0;
            s->initial_frame.identity();
            s->f_1b4 = 0;
            s->body = 0;
            s->f_2dc = 0;
            s->f_2e0 = -100000000.0f;
            s->f_2f0 = 0;
            s->f_2f8 = 0;
            s->f_300 = 0;
            s->f_198 = 0;
            s->f_30c = -1;
            s->f_308 = 1.0f;
            s->f_310 = 0;
            s->f_1d8 = 0;
            s->f_330 = 0;
            s->f_19c = 0;
            s->f_1a0 = 0;
            s->m_move_on = 0;
            e = s;
        }
        return (rglEntity *)e;
    }
}
