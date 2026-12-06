// Mission's attack-vs-geometry query: the swing capsule is tested against the
// building body parts held in the scene's spatial grid.

#include "../../include/mission.h"
#include "../rgl/rgl_body_part.h"
#include "../rgl/rgl_capsule.h"
#include "../rgl/rgl_scene.h"

// Result of rgl_intersect_bodies: the surface normal at 0x00 and the contact
// point at 0x10 (the only part this query reads).
class rglIntersection
{
  public:
    rglVec3 normal;           // 0x00
    rglVec3 point;            // 0x10
    char pad_20[0x30 - 0x20]; // 0x20
};

int rgl_intersect_bodies(rglBody_part const *a, rglBody_part const *b, int count, rglIntersection *out);

// Body-part flags that keep a grid cell out of the query (bit 3 is only
// filtered when the caller passes a false flag).
#define buildings_filter_bits 0x120811e

// WBRE_EQUIV _ZN7Mission31check_attack_collides_buildingsEP7rglVec3R10rglCapsuleRS0_RP12rglBody_partRKb: same
// grid range, same per-cell sorted merge and same intersection loop; the capsule box_min()/box_max() virtual
// calls resolve differently (target devirtualises against the rglCapsule vtable entries, ours dispatches through
// the vtable) which shifts every register and slot below it
bool Mission::check_attack_collides_buildings(rglVec3 *, rglCapsule &capsule, rglVec3 &hit_point,
                                              rglBody_part *&hit_part, bool const &flag)
{
    rglScene_grid &grid = scene->m_grid;

    rglVec3 const *a = capsule.box_min();
    rglVec3 const *b = capsule.box_max();

    // Spatial-grid cell range covering the capsule: the grid members are read as
    // paired (x, y) arrays, so both axes are handled by the same loop.
    int first[2];
    int second[2];
    int const *counts = reinterpret_cast<int const *>(&grid.m_grid_width);
    float const *grid_min = reinterpret_cast<float const *>(&grid.m_min);
    float const *cell_size = reinterpret_cast<float const *>(&grid.m_cell_size);
    float const *lo = reinterpret_cast<float const *>(a);
    float const *hi = reinterpret_cast<float const *>(b);

    for (int axis = 0; axis < 2; ++axis)
    {
        float t = (lo[axis] - grid_min[axis]) / cell_size[axis];
        int last = counts[axis] - 1;
        if (0.0f >= t)
            first[axis] = 0;
        else if (t >= float(last))
            first[axis] = last;
        else
            first[axis] = int(t) + 1;
    }

    for (int axis = 0; axis < 2; ++axis)
    {
        float t = (hi[axis] - grid_min[axis]) / cell_size[axis];
        int last = counts[axis] - 1;
        if (0.0f >= t)
            second[axis] = 0;
        else if (t >= float(last))
            second[axis] = last;
        else
            second[axis] = int(t) + 1;
    }

    int x0 = first[0];
    int y0 = first[1];
    int x1 = second[0];
    int y1 = second[1];

    if (x1 < x0)
        return false;

    rglBody_part *out[8192];
    rglBody_part *temp[8192];
    int out_count = 0;
    unsigned const filter = flag ? buildings_filter_bits : (buildings_filter_bits - 8);

    for (int x = x0; x <= x1; ++x)
    {
        rglScene_grid::Cell *row = grid.m_rows[x];

        for (int y = y0; y <= y1; ++y)
        {
            std::vector<void *> &parts = row[y].m_body_parts;
            int out_i = 0;
            int temp_count = 0;
            int vec_i = 0;

            while ((unsigned long)vec_i < parts.end() - parts.begin())
            {
                rglBody_part *body = static_cast<rglBody_part *>(parts[vec_i]);
                if (body->flags & filter)
                {
                    ++vec_i;
                    continue;
                }

                rglVec3 const *body_max = body->box_max();
                rglVec3 const *body_min = body->box_min();
                bool hit = !(body_max->x < a->x || b->x < body_min->x || body_max->y < a->y ||
                             b->y < body_min->y || body_max->z < a->z || b->z < body_min->z);
                if (!hit)
                {
                    ++vec_i;
                    continue;
                }

                if (out_count > out_i)
                {
                    rglBody_part *existing = out[out_i];
                    if ((uintptr_t)body < (uintptr_t)existing)
                    {
                        temp[temp_count++] = body;
                        ++vec_i;
                        continue;
                    }
                    if (body == existing)
                    {
                        temp[temp_count++] = body;
                        ++out_i;
                        ++vec_i;
                        continue;
                    }
                    temp[temp_count++] = existing;
                    ++out_i;
                    continue;
                }

                temp[temp_count++] = body;
                ++vec_i;
            }

            if (out_count > out_i)
            {
                int final_count = temp_count + (out_count - out_i);
                while (temp_count != final_count)
                    temp[temp_count++] = out[out_i++];
                out_count = temp_count;
            }
            else
            {
                out_count = temp_count;
                if (temp_count == 0)
                    continue;
            }

            for (int q = 0; q < out_count; ++q)
                out[q] = temp[q];
        }
    }

    if (out_count == 0)
        return false;

    for (int q = 0; q < out_count; ++q)
    {
        rglBody_part *body = out[q];
        rglIntersection isect;
        if (rgl_intersect_bodies(&capsule, body, 1, &isect))
        {
            hit_point = isect.point;
            hit_part = body;
            return true;
        }
    }

    return false;
}