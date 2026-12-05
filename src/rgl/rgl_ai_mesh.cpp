// rglAI_mesh: out-of-line operations on the AI navigation mesh.

#include "rgl_ai_mesh.h"

#include <algorithm>
#include <vector>

#include "../../include/basic_game.h"
#include "../../include/mission.h"

// A per-cell AI-face list in rglScene's grid of ground cells. The scene stores
// the cell rows as chunks of strided cells (0x50 bytes each); the same face
// pointer vector lives at 0x30 in each cell.
struct rglScene_ai_face_cell
{
    char pad_0[0x30];
    std::vector<rglAI_mesh_face *> faces; // 0x30
    char pad_48[0x50 - 0x48];
};

struct rglScene_ai_face_grid
{
    char pad_0[8];
    int rows;                       // 0x08
    int cols;                       // 0x0c
    char pad_10[0x28 - 0x10];       // 0x10
    rglScene_ai_face_cell **chunks; // 0x28
};

// WBRE_WIP _ZN10rglAI_mesh16safe_remove_faceEP15rglAI_mesh_face: same reference clearing, cell-vector erase and free-list unlink; GCC 5.4 chooses different loop induction (index vs pointer), stable-vector chunk addressing and register allocation [demoted seed=0xd0048b821cba3558: run #55 (m8:0x3f80a710=0): stop mismatch: target=fault:0x80 vs ours=pages]
void rglAI_mesh::safe_remove_face(rglAI_mesh_face *face)
{
    // Agents hold references to a face as their current/target face, as the
    // last path face, and in their cached path boxes.
    for (int i = 0; i < cur_mission->agents.num; i++)
    {
        Agent &agent = cur_mission->agents[i];
        if (agent.valid)
        {
            if (agent.ai_face == face)
                agent.ai_face = 0;
            if (agent.move_target_face == face)
                agent.move_target_face = 0;
            if (agent.field_a70 == face)
                agent.field_a70 = 0;
            for (int j = 0; j < agent.num_path_points; j++)
            {
                if (agent.path_faces[j] == face)
                    agent.path_faces[j] = 0;
            }
        }
    }

    // Team group orders store the formation face of each group.
    int num_teams = basic_game.mode == 0 ? 264 : 251;
    for (int i = 0; i < num_teams; i++)
    {
        Group_orders *groups = cur_mission->teams[i].groups;
        Group_orders *groups_end = cur_mission->teams[i].groups_end;
        for (Group_orders *group = groups; group != groups_end; group++)
        {
            if (group->formation_face == face)
                group->formation_face = 0;
        }
    }

    // Ground cells keep the faces touching them in a vector.
    rglScene_ai_face_grid *grid = (rglScene_ai_face_grid *)cur_mission->scene;
    for (int i = 0; i < grid->rows; i++)
    {
        for (int j = 0; j < grid->cols; j++)
        {
            std::vector<rglAI_mesh_face *> &faces = grid->chunks[i][j].faces;
            std::vector<rglAI_mesh_face *>::iterator it = std::find(faces.begin(), faces.end(), face);
            if (it != faces.end())
                faces.erase(it);
        }
    }

    // Unlink the face from the mesh's live list and put it on the free list.
    rglAI_mesh_face *head = m_faces.m_head;
    if (face == head)
    {
        m_faces.m_head = face->next;
        if (face == m_faces.m_tail)
            m_faces.m_tail = 0;
    }
    else if (head != 0)
    {
        rglAI_mesh_face *prev = head;
        while (prev != 0 && prev->next != face)
            prev = prev->next;
        if (prev == 0)
            return;
        prev->next = face->next;
        if (face == m_faces.m_tail)
            m_faces.m_tail = prev;
    }
    else
    {
        return;
    }

    rglAI_mesh_face *pool = (rglAI_mesh_face *)m_faces.m_pool;
    face->next = pool->next;
    pool->next = face;
    m_faces.m_count--;
}

// The AI path-finder's open/closed sets are heap queues kept as vector views
// over the object's raw pointer fields; the three freelists live in the target's
// .bss (initialized by the target executable's static constructors).
extern rglList<rglAI_mesh_vertex>::pool s_vertex_pool;
extern rglList<rglAI_mesh_edge>::pool s_edge_pool;
extern rglList<rglAI_mesh_face>::pool s_face_pool;

rglAI_mesh::rglAI_mesh()
{
    m_at_8 = 0;
    m_at_10 = 0;
    m_at_18 = 0;
    rglAIque_vector *open = reinterpret_cast<rglAIque_vector *>(&m_at_8);
    std::make_heap(open->begin(), open->end(), std::less<rglAIque_element>());

    m_at_28 = 0;
    m_at_30 = 0;
    m_at_38 = 0;
    rglAIque_vector2 *closed = reinterpret_cast<rglAIque_vector2 *>(&m_at_28);
    std::make_heap(closed->begin(), closed->end(), std::less<rglAIque_element2>());

    m_vertices.m_head = 0;
    m_vertices.m_tail = 0;
    m_vertices.m_count = 0;
    m_vertices.m_pool = &s_vertex_pool;

    m_edges.m_head = 0;
    m_edges.m_tail = 0;
    m_edges.m_count = 0;
    m_edges.m_pool = &s_edge_pool;

    m_faces.m_head = 0;
    m_faces.m_tail = 0;
    m_faces.m_count = 0;
    m_faces.m_pool = &s_face_pool;

    m_scale_x = 0.57735027f;
    m_scale_y = 0.57735027f;
    m_scale_z = 0.57735027f;

    m_0 = 0;
    m_face_count = 0;
    m_at_b0 = 0;
    m_lod = 1;
}
