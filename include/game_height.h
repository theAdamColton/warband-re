// Campaign-map ground query: Game::get_height_at_point ray-casts a 2D point
// through the scene's spatial grid (the same grid walk rglScene uses for its
// own ground height) and returns the height under the point. Defined inline
// here so the class header stays free of the quad/scene includes.

#ifndef WBRE_GAME_HEIGHT_H
#define WBRE_GAME_HEIGHT_H

#include "game.h"

#include "../src/rgl/rgl_body_part.h"
#include "../src/rgl/rgl_scene.h"
#include "../src/rgl/rgl_scene_map.h"
#include "rgl_quad.h"

#include <cstddef>

// The ground height under pos within scene's grid: the grid cell's body parts
// whose box covers pos, kept when their quad winds all one way around pos,
// intersected with pos's vertical line. Returns 1 when a quad was found.
// WBRE_EQUIV _ZN4Game19get_height_at_pointEP8rglSceneRK7rglVec2Rf: identical grid-index/cell-scan/bounding-box/winding/plane logic and 0/1 result; GCC 5.4 uses a 0x10038 frame (target 0x10058), peels the first winding edge, keeps the hit count in a register and calls box_max/box_min through loaded vtable slots with a null fallback instead of direct calls.
inline int Game::get_height_at_point(rglScene *scene, const rglVec2 &pos, float &height)
{
    int idx[2];
    for (int j = 0; j < 2; j++)
    {
        float f = (pos.v[j] - scene->m_grid.m_min.v[j]) / scene->m_grid.m_cell_size.v[j];
        if (f <= 0.0f)
            idx[j] = 0;
        else
        {
            int last = (j == 0 ? scene->m_grid.m_grid_width : scene->m_grid.m_grid_height) - 1;
            idx[j] = (f >= (float)last) ? last : (int)f + 1;
        }
    }
    rglScene_map::Cell *cell = ((rglScene_map::Cell **)scene->m_grid.m_rows)[idx[0]] + idx[1];
    rglBody_part *temp[8192];
    int count = 0;
    std::vector<rglBody_part *> const &parts = cell->m_body_parts;
    for (size_t i = 0; i < parts.size(); i++)
    {
        rglBody_part *part = parts[i];
        if (part->flags & 0x1200100)
            continue;
        rglVec3 *bmax = part->box_max();
        rglVec3 *bmin = part->box_min();
        if (pos.x >= bmin->x && bmax->x >= pos.x && pos.y >= bmin->y && bmax->y >= pos.y)
            temp[count++] = part;
    }
    for (int i = 0; i < count; i++)
    {
        rglBody_part *part = temp[i];
        if (part->field_8 < 0)
            continue;
        if ((part->flags & 0x10004) == 4)
            continue;
        rglQuad *q = (rglQuad *)part;
        if (q->vertices[4].z < 0.04f)
            continue;
        int n = q->vertex_count;
        bool inside = true;
        for (int j = 0; j < n; j++)
        {
            rglVec3 const &a = q->world_vertices[j];
            rglVec3 const &b = q->world_vertices[(j + 1) % n];
            float cross = (b.x - a.x) * (pos.y - a.y) - (b.y - a.y) * (pos.x - a.x);
            if (cross < 0.0f)
            {
                inside = false;
                break;
            }
        }
        if (inside)
        {
            rglVec3 const &v0 = q->world_vertices[0];
            rglVec3 const &nrm = q->vertices[4];
            height = v0.z - ((pos.y - v0.y) * nrm.y + (pos.x - v0.x) * nrm.x) / nrm.z;
            return 1;
        }
    }
    return 0;
}

#endif // WBRE_GAME_HEIGHT_H