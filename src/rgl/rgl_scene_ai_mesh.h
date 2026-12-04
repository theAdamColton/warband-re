// Inline rglScene AI-mesh neighbour search. Kept in its own header so that
// rgl_io.h (pulled in by rgl_ai_mesh.h) is not forced on every rglScene user.

#ifndef WBRE_RGL_SCENE_AI_MESH_H
#define WBRE_RGL_SCENE_AI_MESH_H

#include <math.h>

#include "rgl_ai_mesh.h"
#include "rgl_scene.h"

// WBRE_EQUIV _ZNK8rglScene43get_neighbour_ai_mesh_face_for_position_auxERK7rglVec3PK15rglAI_mesh_faceRKiiRPS3_Rf: GCC inlines one level of the recursive call (register allocation, stack frame and loop-inversion differ)
inline void rglScene::get_neighbour_ai_mesh_face_for_position_aux(const rglVec3 &pos,
                                                                  const rglAI_mesh_face *face,
                                                                  const int &max_depth, int depth,
                                                                  rglAI_mesh_face *&result,
                                                                  float &distance) const
{
    if (!m_ai_mesh_stamp)
        return;
    if (result != 0)
        return;
    if (face->vertex_count < 1)
        return;
    float max_height = 1.5f;
    for (int i = 1; i <= face->vertex_count; i++)
    {
        rglAI_mesh_face *neighbour = face->neighbours[i - 1];
        if (!neighbour)
            continue;
        if (!neighbour->f_a4)
            continue;
        if (face->f_28 >= *m_ai_mesh_stamp)
            continue;
        neighbour->f_28 = *m_ai_mesh_stamp;
        float y = pos.y;
        float x = pos.x;
        int j;
        for (j = 0; j < neighbour->vertex_count; j++)
        {
            rglAI_mesh_vertex *a = neighbour->vertices[j];
            rglAI_mesh_vertex *b = neighbour->vertices[(j + 1) % neighbour->vertex_count];
            if ((b->f_8 - a->f_8) * (y - a->f_c) - (b->f_c - a->f_c) * (x - a->f_8) < 0.0f)
                break;
        }
        if (j >= neighbour->vertex_count)
        {
            rglAI_mesh_vertex *v = neighbour->vertices[0];
            float d =
                fabsf(pos.z - (v->f_10 - ((x - v->f_8) * neighbour->f_44 + (y - v->f_c) * neighbour->f_48) /
                                             neighbour->f_4c));
            if (d < max_height)
            {
                if (d < distance)
                {
                    result = neighbour;
                    distance = d;
                    return;
                }
            }
        }
        if (result != 0)
            return;
        if (depth < max_depth)
        {
            get_neighbour_ai_mesh_face_for_position_aux(pos, neighbour, max_depth, depth + 1, result,
                                                        distance);
            if (result != 0)
                return;
        }
    }
}

#endif
