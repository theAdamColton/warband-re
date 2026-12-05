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

// Linear scan over every AI-mesh face: the face whose polygon contains pos (or
// comes closest to it) wins; a face directly under/above pos (cost 0) beats any
// offset face.
// WBRE_EQUIV _ZN8rglScene37get_nearest_ai_mesh_face_for_positionERK7rglVec3: identical scan/penalty/candidate logic; GCC 5.4 negates ny with a subtraction instead of the target's xorps sign flip, uses a 0x48 frame (no NaN-sqrtf spills) and schedules the face loop differently
inline rglAI_mesh_face *rglScene::get_nearest_ai_mesh_face_for_position(const rglVec3 &pos)
{
    rglAI_mesh *ai_mesh = (rglAI_mesh *)m_ai_mesh_stamp;
    if (!ai_mesh)
        return 0;
    rglAI_mesh_face *result = get_nearest_ai_mesh_face_for_position_using_grid(pos);
    if (result)
        return result;
    result = 0;
    rglAI_mesh_face *face = ai_mesh->face_head();
    if (!face)
        return 0;
    float best = 10000.0f;
    bool found = false;
    for (; face; face = face->next)
    {
        if (!face->f_a4)
            continue;
        float dist = 0.0f;
        bool updated = false;
        if (face->vertex_count > 0)
        {
            for (int i = 0; i < face->vertex_count; i++)
            {
                rglAI_mesh_vertex *a = face->vertices[i];
                rglAI_mesh_vertex *b = face->vertices[(i + 1) % face->vertex_count];
                float dx = b->f_8 - a->f_8;
                float dy = b->f_c - a->f_c;
                float len = sqrtf(dx * dx + dy * dy);
                float nx, ny;
                if (len > 0.0f)
                {
                    nx = dx / len;
                    ny = dy / len;
                }
                else
                {
                    nx = 1.0f;
                    ny = 0.0f;
                }
                float cross = nx * (pos.x - a->f_8) - ny * (pos.y - a->f_c);
                if (cross > 0.0f && cross > dist)
                {
                    dist = cross;
                    updated = true;
                }
            }
            if (!updated)
                dist = 0.0f;
        }
        rglAI_mesh_vertex *v = face->vertices[0];
        float plane_z =
            v->f_10 - ((pos.x - v->f_8) * face->f_44 + (pos.y - v->f_c) * face->f_48) / face->f_4c;
        float d = pos.z - plane_z;
        float penalty;
        if (d > -1.0f && d < 0.1f)
            penalty = 0.0f;
        else
            penalty = fabsf(d);
        float cost = dist + penalty;
        if (cost <= 0.0f)
        {
            if (fabsf(d) < 1.5f)
            {
                if (!found)
                {
                    found = true;
                    best = fabsf(d);
                    result = face;
                }
                else if (fabsf(d) < best)
                {
                    best = fabsf(d);
                    result = face;
                }
            }
        }
        else
        {
            if (!found && cost < 10.0f && cost < best)
            {
                best = cost;
                result = face;
            }
        }
    }
    return result;
}

#endif
