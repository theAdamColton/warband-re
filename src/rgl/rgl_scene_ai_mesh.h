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

// One rglScene spatial-grid cell (rglScene_map layout), viewed through the
// AI-face list stored at 0x30; the cell stride is 0x50.
struct rglScene_ai_grid_cell
{
    char pad_00[0x30];
    std::vector<rglAI_mesh_face *> faces; // 0x30
    char pad_48[0x08];                    // 0x48 entity entry (unused here)
};

// Grid-accelerated nearest-face search. The cell containing pos is checked
// first: a face whose polygon contains pos (all edge cross products >= 0) and
// whose plane lies within 1.5 of pos.z is returned at once. Otherwise the 3x3
// neighbourhood (centre first, then the eight neighbours in bounds) is scanned
// for the face with the smallest cost (largest edge crossing plus the height
// penalty, at most 10 and below the running best); the first cell that yields
// a candidate wins. Kept noinline so the caller below keeps a real call site
// (as in the original build), mirroring rglScene_map::insert_body_aux.
// WBRE_WIP _ZNK8rglScene48get_nearest_ai_mesh_face_for_position_using_gridERK7rglVec3: identical centre-cell fast path, 3x3 neighbour scan, crossing/penalty cost and first-candidate-wins semantics; GCC 5.4 keeps idx in a stack array and iterates the nine offsets through a switch loop where the target unrolls a nine-way jump table over hand-computed cell addresses, so only register allocation, block layout and the (behaviour-free) re-scan of stale cell pointers differ [demoted seed=0x5533fc0976be7538: run #184 (m4:0x3f000044=0): stop mismatch: target=ret vs ours=fault:0x13130326b6f7e]
__attribute__((noinline)) inline rglAI_mesh_face *
rglScene::get_nearest_ai_mesh_face_for_position_using_grid(const rglVec3 &pos) const
{
    if (!m_ai_mesh_stamp)
        return 0;

    int idx[2];
    for (int j = 0; j < 2; j++)
    {
        float f = (pos.v[j] - m_grid.m_min.v[j]) / m_grid.m_cell_size.v[j];
        if (f <= 0.0f)
            idx[j] = 0;
        else
        {
            int last = (j == 0 ? m_grid.m_grid_width : m_grid.m_grid_height) - 1;
            if (f >= (float)last)
                idx[j] = last;
            else
                idx[j] = (int)f + 1;
        }
    }

    rglScene_ai_grid_cell **rows = (rglScene_ai_grid_cell **)m_grid.m_rows;
    rglScene_ai_grid_cell *cell = rows[idx[0]] + idx[1];
    if (cell->faces.begin() != cell->faces.end())
    {
        for (std::vector<rglAI_mesh_face *>::const_iterator it = cell->faces.begin(); it != cell->faces.end();
             ++it)
        {
            rglAI_mesh_face *part = *it;
            if (!part->f_a4)
                continue;
            int count = part->vertex_count;
            bool inside = true;
            for (int i = 0; i < count; i++)
            {
                rglAI_mesh_vertex *b = part->vertices[i];
                rglAI_mesh_vertex *a = part->vertices[(i + 1) % count];
                float cross = (a->f_8 - b->f_8) * (pos.y - b->f_c) - (a->f_c - b->f_c) * (pos.x - b->f_8);
                if (cross < 0.0f)
                {
                    inside = false;
                    break;
                }
            }
            if (inside)
            {
                rglAI_mesh_vertex *v = part->vertices[0];
                float plane_z =
                    v->f_10 - ((pos.x - v->f_8) * part->f_44 + (pos.y - v->f_c) * part->f_48) / part->f_4c;
                float d = pos.z - plane_z;
                if (d < 0.0f)
                    d = -d;
                if (d < 1.5f && d < 10000.0f)
                    return part;
            }
        }
    }

    rglAI_mesh_face *result = 0;
    float best = 10000.0f;
    int x = idx[0];
    int y = idx[1];
    int width = m_grid.m_grid_width;
    int height = m_grid.m_grid_height;
    for (int k = 0; k < 9; k++)
    {
        // Centre cell first, then the eight neighbours in the target's order;
        // each neighbour is bounds-checked on its varying coordinate only (the
        // target skips out-of-range neighbours by re-reading a stale cell
        // pointer, which re-scans an already-scanned list and is inert).
        int cx = x;
        int cy = y;
        bool ok;
        switch (k)
        {
        case 0:
            ok = true;
            break;
        case 1:
            cy = y - 1;
            ok = y > 0;
            break;
        case 2:
            cy = y + 1;
            ok = y + 1 < height;
            break;
        case 3:
            cx = x - 1;
            ok = x > 0;
            break;
        case 4:
            cx = x + 1;
            ok = x + 1 < width;
            break;
        case 5:
            cx = x - 1;
            cy = y - 1;
            ok = x > 0 && y > 0;
            break;
        case 6:
            cx = x - 1;
            cy = y + 1;
            ok = x > 0 && y + 1 < height;
            break;
        case 7:
            cx = x + 1;
            cy = y - 1;
            ok = x + 1 < width && y > 0;
            break;
        default:
            cx = x + 1;
            cy = y + 1;
            ok = x + 1 < width && y + 1 < height;
            break;
        }
        if (!ok)
            continue;
        rglScene_ai_grid_cell *n = rows[cx] + cy;
        if (n->faces.begin() == n->faces.end())
            continue;
        result = 0;
        for (std::vector<rglAI_mesh_face *>::const_iterator it = n->faces.begin(); it != n->faces.end(); ++it)
        {
            rglAI_mesh_face *part = *it;
            if (!part->f_a4)
                continue;
            int count = part->vertex_count;
            float dist = 0.0f;
            bool any = false;
            if (count > 0)
            {
                for (int i = 0; i < count; i++)
                {
                    rglAI_mesh_vertex *a = part->vertices[i];
                    rglAI_mesh_vertex *b = part->vertices[(i + 1) % count];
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
                        nx = 0.0f;
                        ny = 1.0f;
                    }
                    float cross = ny * (pos.x - a->f_8) - nx * (pos.y - a->f_c);
                    if (!(cross < 0.0f))
                    {
                        if (cross > dist)
                            dist = cross;
                        any = true;
                    }
                }
            }
            if (!any)
                dist = 0.0f;
            rglAI_mesh_vertex *v = part->vertices[0];
            float plane_z =
                v->f_10 - ((pos.x - v->f_8) * part->f_44 + (pos.y - v->f_c) * part->f_48) / part->f_4c;
            float d = pos.z - plane_z;
            float penalty;
            if (d > -1.0f && d < 0.1f)
                penalty = 0.0f;
            else
                penalty = fabsf(d);
            float cost = dist + penalty;
            if (cost > 10.0f && cost < best)
            {
                best = cost;
                result = part;
            }
        }
        if (result)
            break;
    }
    return result;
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
