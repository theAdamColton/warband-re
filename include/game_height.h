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
#include "map_scene.h"
#include "rgl_quad.h"

#include <cstddef>

// The terrain-type gate of get_random_point_near_pos: the map quad under the
// candidate point must be water (type 7) or, with `flag`, a plain type whose
// low 3 bits are zero; without `flag` any land type (low 3 bits 2..6) counts.
static inline int map_quad_terrain_ok(const rglQuad *quad, bool flag)
{
    int type = basic_game.map_scene->mesh->faces[quad->field_8].terrain_type;
    if (flag)
        return (type & 7) == 0 || type == 7;
    return ((unsigned)(type & 7) - 2u) <= 4u || type == 7;
}

// The ground quad containing pos: the campaign-map grid cell under pos yields
// the body parts whose box covers pos (the 0x1200100-flagged ones skipped),
// and the first candidate passing the field_8/normal-height/polygon-winding
// checks is returned; 0 when no quad contains pos.
static inline __attribute__((noinline)) rglQuad *find_ground_quad_at(const rglVec2 &pos)
{
    // The campaign map carries the same spatial grid at offset 0.
    rglScene_grid &grid = *reinterpret_cast<rglScene_grid *>(basic_game.map_scene);
    int idx[2];
    for (int j = 0; j < 2; j++)
    {
        float f = (pos.v[j] - grid.m_min.v[j]) / grid.m_cell_size.v[j];
        if (f <= 0.0f)
            idx[j] = 0;
        else
        {
            int last = (j == 0 ? grid.m_grid_width : grid.m_grid_height) - 1;
            idx[j] = (f >= (float)last) ? last : (int)f + 1;
        }
    }
    rglScene_grid::Cell *cell = grid.m_rows[idx[0]] + idx[1];
    rglBody_part *found[8192];
    int count = 0;
    std::vector<void *> const &parts = cell->m_body_parts;
    // Read the vector's begin before its end, like the target's two loads
    // (a wild cell pointer faults on the first load: begin, then end).
    void *const *data = parts.data();
    size_t nparts = parts.size();
    for (size_t i = 0; i < nparts; i++)
    {
        rglBody_part *part = static_cast<rglBody_part *>(data[i]);
        if (part->flags & 0x1200100)
            continue;
        rglVec3 *bmax = part->box_max();
        rglVec3 *bmin = part->box_min();
        // The target's four jb-skips drop a part when any comparison is
        // "less than" OR unordered, so the keep-test is the >= conjunction
        // (NaN box coordinates drop the part, as with jb).
        if (!(pos.x >= bmin->x && bmax->x >= pos.x && pos.y >= bmin->y && bmax->y >= pos.y))
            continue;
        found[count++] = part;
    }
    for (int i = 0; i < count; i++)
    {
        rglQuad *quad = static_cast<rglQuad *>(found[i]);
        if (quad->field_8 < 0)
            continue;
        if (quad->vertices[4].z < 0.04f)
            continue;
        int n = quad->vertex_count;
        int j = 0;
        bool inside = true;
        while (true)
        {
            if (j >= n)
                break;
            j++;
            const rglVec3 &a = quad->world_vertices[j - 1];
            const rglVec3 &b = quad->world_vertices[j % n];
            float cross = (pos.y - a.y) * (b.x - a.x) - (pos.x - a.x) * (b.y - a.y);
            if (cross < 0.0f)
            {
                inside = false;
                break;
            }
        }
        if (inside)
            return quad;
    }
    return 0;
}

// The random point within `radius` of pos (written to out, which starts at pos)
// whose map quad passes the terrain gate, sampled up to 50000 times; the last
// candidate stays in out even when the gate fails. The cached quad is reused
// while the candidate winds inside it; otherwise the grid is re-queried. The
// gate outcome (0/1) is the return value; 0 when no candidate passed within
// the attempt budget.
// WBRE_EQUIV _ZN4Game25get_random_point_near_posE7rglVec2fRS0_b: identical random sequence (vc_rand_seed LCG, two draws per try), radius test, out update, cached-quad winding reuse, grid re-query (noinline helper, as the target's static sub_10294e0), terrain gate and the 50000-try budget; GCC 5.4 assigns the parameters/locals to different registers (r15/r12/r13 vs r13/rbp/r14), lays the blocks out differently and spills the float state through the frame in the sqrtf-NaN and helper-call paths -- codegen only.
inline bool Game::get_random_point_near_pos(rglVec2 pos, float radius, rglVec2 &out, bool flag)
{
    out = pos;
    rglQuad *quad = 0;
    int tries = 0;
    while (true)
    {
        tries++;
        unsigned int seed = vc_rand_seed;
        unsigned int s1 = seed * 0x343fd + 0x269ec3;
        unsigned int s2 = s1 * 0x343fd + 0x269ec3;
        vc_rand_seed = s2;
        float r1 = (float)(((s1 >> 16) & 0x7fff) % 15817) / 15817.0f;
        float r2 = (float)(((s2 >> 16) & 0x7fff) % 15817) / 15817.0f;
        float dx = ((r1 + r1) - 1.0f) * radius;
        float dy = ((r2 + r2) - 1.0f) * radius;
        float dist = sqrtf(dx * dx + dy * dy);
        int result = 0;
        if (dist <= radius)
        {
            out.x = dx + pos.x;
            out.y = dy + pos.y;
            if (quad != 0 && !(0.04f > quad->vertices[4].z))
            {
                int n = quad->vertex_count;
                int i = 0;
                bool outside = false;
                while (true)
                {
                    if (i >= n)
                        break;
                    i++;
                    const rglVec3 &a = quad->world_vertices[i - 1];
                    const rglVec3 &b = quad->world_vertices[i % n];
                    float cross = (b.x - a.x) * (out.y - a.y) - (b.y - a.y) * (out.x - a.x);
                    if (cross < 0.0f)
                    {
                        outside = true;
                        break;
                    }
                }
                if (!outside)
                    result = map_quad_terrain_ok(quad, flag);
                else
                {
                    quad = find_ground_quad_at(out);
                    if (quad != 0)
                        result = map_quad_terrain_ok(quad, flag);
                }
            }
            else
            {
                quad = find_ground_quad_at(out);
                if (quad != 0)
                    result = map_quad_terrain_ok(quad, flag);
            }
        }
        if (tries > 49999)
            return result;
        if (result != 0)
            return result;
    }
}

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