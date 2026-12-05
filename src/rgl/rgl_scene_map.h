// rglScene_map: the uniform spatial grid used by rglScene for body parts and
// entities. The layout is pinned by the disassembly: the grid dimensions at
// 0x08/0x0c, the row array at 0x28 and the cell stride 0x50.

#ifndef WBRE_RGL_SCENE_MAP_H
#define WBRE_RGL_SCENE_MAP_H

#include <algorithm>
#include <list>
#include <vector>

#include "rgl_composite_body.h"
#include "rgl_entity.h"
#include "rgl_vec.h"

class rglBody_part;

class rglScene_map
{
  public:
    // One entity/cell occupancy node: the cell keeps the head of its list at
    // 0x48 and the entity keeps its own node chain (see rglScene).
    struct Entity_entry
    {
        Entity_entry *next; // 0x00
        Entity_entry *prev; // 0x08
        rglEntity *entity;  // 0x10
    };

    // One grid cell: body parts in the sorted vector, plus the entity bucket.
    struct Cell
    {
        std::vector<rglBody_part *> m_body_parts; // 0x00
        std::list<rglBody_part *> m_bodies;       // 0x18
        std::vector<rglBody_part *> m_at_0x30;    // 0x30
        Entity_entry *m_entities;                 // 0x48
    };

    // Chunk pool shared with rglList: page arrays plus the free-list head.
    struct Pool
    {
        std::list<void *> pages; // 0x00
        int page_size;           // 0x18
        void *free;              // 0x20

        void clear()
        {
            for (std::list<void *>::iterator it = pages.begin(); it != pages.end(); ++it)
            {
                delete[] static_cast<char *>(*it);
            }
            pages.clear();
            free = 0;
        }

        ~Pool()
        {
            for (std::list<void *>::iterator it = pages.begin(); it != pages.end(); ++it)
            {
                delete[] static_cast<char *>(*it);
            }
            pages.clear();
        }
    };

    ~rglScene_map()
    {
        for (int i = 0; i < m_grid_width; ++i)
        {
            delete[] m_rows[i];
        }
        delete[] m_rows;

        m_pool30.clear();
        m_pool58.clear();
        if (m_at_0x80 != 0)
        {
            delete static_cast<char *>(m_at_0x80);
        }
    }

    void insert_body_part(rglBody_part *part);

    // Entities whose bounding box intersects (lo, hi): the grid cells covering
    // the box are scanned, each cell's entity list is checked for AABB
    // overlap, and the result is sorted and deduplicated.
    // WBRE_EQUIV _ZNK12rglScene_map21get_entities_near_boxERK7rglVec3S2_RSt6vectorIP9rglEntitySaIS5_EE: identical grid walk / AABB overlap / sort-unique-erase logic; GCC 5.4 inlining decisions differ in the standalone header compile (target inlines std::unique+erase and the vector grow path, ours calls __introsort_loop/__final_insertion_sort/__insertion_sort/std::unique/_M_realloc_insert out-of-line) and register allocation differs
    void get_entities_near_box(const rglVec3 &lo, const rglVec3 &hi, std::vector<rglEntity *> &out) const
    {
        out.clear();
        int min_idx[2];
        int max_idx[2];
        for (int j = 0; j < 2; ++j)
        {
            float f = (lo.v[j] - m_min.v[j]) / m_cell_size.v[j];
            if (f <= 0.0f)
            {
                min_idx[j] = 0;
            }
            else
            {
                int last = m_grid[j] - 1;
                if (f >= (float)last)
                    min_idx[j] = last;
                else
                    min_idx[j] = (int)f + 1;
            }
        }
        for (int j = 0; j < 2; ++j)
        {
            float f = (hi.v[j] - m_min.v[j]) / m_cell_size.v[j];
            if (f <= 0.0f)
            {
                max_idx[j] = 0;
            }
            else
            {
                int last = m_grid[j] - 1;
                if (f >= (float)last)
                    max_idx[j] = last;
                else
                    max_idx[j] = (int)f + 1;
            }
        }
        if (max_idx[0] < min_idx[0])
            return;
        for (int x = min_idx[0]; x <= max_idx[0]; ++x)
        {
            for (int y = min_idx[1]; y <= max_idx[1]; ++y)
            {
                const Entity_entry *node = m_rows[x][y].m_entities;
                while (node != 0)
                {
                    rglEntity *entity = node->entity;
                    rglVec3 *b_max = entity->box_max();
                    rglVec3 *b_min = entity->box_min();
                    if (lo.x <= b_max->x && b_min->x <= hi.x && lo.y <= b_max->y && b_min->y <= hi.y &&
                        lo.z <= b_max->z && b_min->z <= hi.z)
                    {
                        out.push_back(entity);
                    }
                    node = node->next;
                }
            }
        }
        std::sort(out.begin(), out.end());
        out.erase(std::unique(out.begin(), out.end()), out.end());
    }

    // WBRE_EQUIV _ZN12rglScene_map15insert_body_auxEP12rglBody_part: identical grid-insert logic; GCC needs noinline to keep the recursive call out of line, and uses a scaled loop index / different register allocation
    __attribute__((noinline)) void insert_body_aux(rglBody_part *part)
    {
        if (part->body_type() == 3)
        {
            rglComposite_body *composite = static_cast<rglComposite_body *>(part);
            for (int i = 0; i < composite->part_count_; ++i)
            {
                rglBody_part *child = composite->parts_[i];
                if (child->body_type() == 3)
                {
                    insert_body_aux(child);
                }
                else
                {
                    int min_idx[2];
                    int max_idx[2];

                    for (int j = 0; j < 2; ++j)
                    {
                        float f = (child->box_min()->v[j] - m_min[j]) / m_cell_size[j];
                        if (f <= 0.0f)
                        {
                            min_idx[j] = 0;
                        }
                        else
                        {
                            int last = m_grid[j] - 1;
                            if (f < (float)last)
                            {
                                last = (int)f + 1;
                            }
                            min_idx[j] = last;
                        }
                    }

                    for (int j = 0; j < 2; ++j)
                    {
                        float f = (child->box_max()->v[j] - m_min[j]) / m_cell_size[j];
                        if (f <= 0.0f)
                        {
                            max_idx[j] = 0;
                        }
                        else
                        {
                            int last = m_grid[j] - 1;
                            if (f < (float)last)
                            {
                                last = (int)f + 1;
                            }
                            max_idx[j] = last;
                        }
                    }

                    for (int x = min_idx[0]; x <= max_idx[0]; ++x)
                    {
                        for (int y = min_idx[1]; y <= max_idx[1]; ++y)
                        {
                            Cell &cell = m_rows[x][y];
                            std::vector<rglBody_part *>::iterator it = cell.m_body_parts.begin();
                            while (it != cell.m_body_parts.end() && *it < child)
                            {
                                ++it;
                            }
                            cell.m_body_parts.insert(it, child);
                            cell.m_bodies.push_back(child);
                        }
                    }

                    *reinterpret_cast<long long *>(&child->field_14) =
                        *reinterpret_cast<long long *>(min_idx);
                    *reinterpret_cast<long long *>(&child->field_1c) =
                        *reinterpret_cast<long long *>(max_idx);
                }
            }
        }
        else if (part->body_type() != 4)
        {
            insert_body_part(part);
        }
    }

  private:
    int m_width;  // 0x00
    int m_height; // 0x04
    union
    {
        struct
        {
            int m_grid_width;  // 0x08
            int m_grid_height; // 0x0c
        };
        int m_grid[2];
    };
    rglVec2 m_min;       // 0x10
    rglVec2 m_max;       // 0x18
    rglVec2 m_cell_size; // 0x20
    Cell **m_rows;       // 0x28
    Pool m_pool30;       // 0x30
    Pool m_pool58;       // 0x58
    void *m_at_0x80;     // 0x80
};

#endif
