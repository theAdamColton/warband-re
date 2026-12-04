// Inline rglScene::get_neighbour_ai_mesh_face_for_position: checks the
// neighbours of a face itself and leaves deeper levels to the out-of-line
// get_neighbour_ai_mesh_face_for_position_aux (rgl_scene_ai_mesh.h).

#ifndef WBRE_RGL_SCENE_AI_FACE_H
#define WBRE_RGL_SCENE_AI_FACE_H

#include <math.h>

#include "rgl_ai_mesh.h"
#include "rgl_scene.h"

inline rglAI_mesh_face *rglScene::get_neighbour_ai_mesh_face_for_position(const rglVec3 &pos,
                                                                          rglAI_mesh_face *face)
{
    int max_depth = 2;
    rglAI_mesh_face *result = 0;
    float distance = 100000.0f;
    ((rglAI_mesh *)m_ai_mesh_stamp)->advance_stamp();
    for (int i = 0; i < face->vertex_count && !result; i++)
    {
        rglAI_mesh_face *neighbour = face->neighbours[i];
        if (!neighbour || !neighbour->f_a4 || face->f_28 >= *m_ai_mesh_stamp)
            continue;
        neighbour->f_28 = *m_ai_mesh_stamp;
        int j;
        for (j = 0; j < neighbour->vertex_count; j++)
        {
            rglAI_mesh_vertex *a = neighbour->vertices[j];
            rglAI_mesh_vertex *b = neighbour->vertices[(j + 1) % neighbour->vertex_count];
            if ((b->f_8 - a->f_8) * (pos.y - a->f_c) - (b->f_c - a->f_c) * (pos.x - a->f_8) < 0.0f)
                break;
        }
        if (j >= neighbour->vertex_count)
        {
            rglAI_mesh_vertex *v = neighbour->vertices[0];
            float d = fabsf(
                pos.z - (v->f_10 - ((pos.x - v->f_8) * neighbour->f_44 + (pos.y - v->f_c) * neighbour->f_48) /
                                       neighbour->f_4c));
            if (d < 1.5f && d < distance)
            {
                distance = d;
                result = neighbour;
                break;
            }
        }
        if (!result && max_depth > 0)
            get_neighbour_ai_mesh_face_for_position_aux(pos, neighbour, max_depth, 1, result, distance);
    }
    return result;
}

#endif
