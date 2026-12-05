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

#endif