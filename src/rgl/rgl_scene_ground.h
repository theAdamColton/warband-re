// rglScene::get_first_quad_part_for_ground: the ground-quad scan, kept out of
// rgl_scene.h so the scene header stays free of the quad/composite/io includes.

#ifndef WBRE_RGL_SCENE_GROUND_H
#define WBRE_RGL_SCENE_GROUND_H

#include <list>

#include "../../include/rgl_quad.h"
#include "rgl_body_part.h"
#include "rgl_composite_body.h"
#include "rgl_scene.h"
#include "rgl_scene_map.h"

// A quad's ground worthiness is its face normal's .z (vertices[4]); 0.35 is
// the "clearly a floor" threshold.
// WBRE_EQUIV _ZN8rglScene30get_first_quad_part_for_groundEv: identical grid/list walks, body_type dispatch, 0.35 threshold and best-normal tracking; GCC 5.4 uses a deeper frame (0x38 vs 0x28), spills the list object pointer and splits the shared early-return into two copies instead of the target's single tail (461 vs 429 bytes)
inline rglBody_part *rglScene::get_first_quad_part_for_ground()
{
    if (m_grid_width <= 0)
        return 0;
    rglScene_map::Cell **rows = (rglScene_map::Cell **)m_rows;
    rglBody_part *best = 0;
    for (int row = 0; row < m_grid_width; row++)
    {
        for (int col = 0; col < m_grid_height; col++)
        {
            rglScene_map::Cell &cell = rows[row][col];
            for (std::list<rglBody_part *>::iterator it = cell.m_bodies.begin(); it != cell.m_bodies.end();
                 ++it)
            {
                rglBody_part *part = *it;
                if (part->body_type() == 2)
                {
                    float f = ((rglQuad *)part)->vertices[4].z;
                    if (f >= 0.35f)
                        return part;
                    if (best == 0)
                        best = part;
                    else if (f > ((rglQuad *)best)->vertices[4].z)
                        best = part;
                }
                if (part->body_type() == 3)
                {
                    rglComposite_body *composite = (rglComposite_body *)part;
                    for (int i = 0; i < composite->part_count_; i++)
                    {
                        rglBody_part *child = composite->parts_[i];
                        if (child->body_type() == 2)
                        {
                            float f = ((rglQuad *)child)->vertices[4].z;
                            if (f >= 0.35f)
                                return child;
                            if (best == 0)
                                best = child;
                            else if (f > ((rglQuad *)best)->vertices[4].z)
                                best = child;
                        }
                    }
                }
            }
        }
    }
    return best;
}

// Ground height under pos: scan the spatial-grid cell for body parts whose
// bounding box covers pos.x/pos.y, keep the quads whose edges all wind one way
// around pos, and intersect pos's vertical line with the quad's first-vertex
// plane.
// WBRE_WIP _ZNK8rglScene20get_ground_height_atERK7rglVec3RfRP7rglQuad: identical grid-index/cell-scan/bounding-box/winding/plane/pending-selection logic; GCC 5.4 keeps the axis loop rolled (target unrolls it), uses a 0x10038 frame (target 0x10048), and calls box_max/box_min through a loaded vtable slot with a null fallback instead of a direct virtual call [demoted seed=0x212d34c6ef1cc6b9: run #15 (float): return (xmm01) differs: target=0x4e82400000000000c95bba00 vs ours=0x4e8240000000000043480000]
inline void rglScene::get_ground_height_at(const rglVec3 &pos, float &height, rglQuad *&quad) const
{
    height = -1000000.0f;
    int idx[2];
    for (int j = 0; j < 2; j++)
    {
        float f = (pos.v[j] - m_min.v[j]) / m_cell_size.v[j];
        if (f <= 0.0f)
            idx[j] = 0;
        else
        {
            int last = (j == 0 ? m_grid_width : m_grid_height) - 1;
            if (f >= (float)last)
                idx[j] = last;
            else
                idx[j] = (int)f + 1;
        }
    }
    rglScene_map::Cell *cell = ((rglScene_map::Cell **)m_rows)[idx[0]] + idx[1];
    rglBody_part *temp[8192];
    int count = 0;
    const std::vector<rglBody_part *> &parts = cell->m_body_parts;
    for (size_t i = 0; i < parts.size(); i++)
    {
        rglBody_part *part = parts[i];
        if (part->flags & 0x1200302)
            continue;
        rglVec3 *bmax = part->box_max();
        rglVec3 *bmin = part->box_min();
        if (pos.x >= bmin->x && bmax->x >= pos.x && pos.y >= bmin->y && bmax->y >= pos.y)
            temp[count++] = part;
    }
    quad = 0;
    float best = height;
    float pending = 100000.0f;
    rglQuad *pending_quad = 0;
    for (int i = 0; i < count; i++)
    {
        rglBody_part *part = temp[i];
        if (part->field_8 < 0)
            continue;
        if ((part->flags & 0x10004) == 4)
            continue;
        rglQuad *q = (rglQuad *)part;
        float sz = q->vertices[4].z;
        if (sz < 0.04f)
            continue;
        int n = q->vertex_count;
        bool inside = true;
        for (int j = 0; j < n; j++)
        {
            rglVec3 &a = q->world_vertices[j];
            rglVec3 &b = q->world_vertices[(j + 1) % n];
            float cross = (b.x - a.x) * (pos.y - a.y) - (b.y - a.y) * (pos.x - a.x);
            if (cross < 0.0f)
            {
                inside = false;
                break;
            }
        }
        if (!inside)
            continue;
        rglVec3 &v0 = q->world_vertices[0];
        rglVec3 &nrm = q->vertices[4];
        float z = v0.z - ((pos.x - v0.x) * nrm.x + (pos.y - v0.y) * nrm.y) / nrm.z;
        if (z < pos.z + 1.0f)
        {
            if (z > best)
            {
                height = z;
                quad = q;
                best = z;
            }
        }
        else
        {
            if (pending > best)
            {
                pending = z;
                pending_quad = q;
            }
        }
    }
    if (best <= -900000.0f)
    {
        height = pending;
        quad = pending_quad;
    }
}

#endif