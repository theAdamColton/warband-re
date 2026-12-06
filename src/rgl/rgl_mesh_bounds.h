// rglMesh::recompute_bounding_box and rglMesh::compute_bounding_box bodies.
//
// Inline, like create_copy (rgl_mesh_copy.h): the class declaration in
// rgl_entity.h only declares it, so TUs that never call it (the window
// manager's matte-mesh builder included) keep the out-of-line call site.

#ifndef WBRE_RGL_MESH_BOUNDS_H
#define WBRE_RGL_MESH_BOUNDS_H

#include <cmath>
#include <vector>

#include "rgl_entity.h"
#include "../../include/rgl_skeleton_frames.h"

// Resets the bounding volume and walks the base-mesh chain (only when this
// mesh has no faces of its own), then rebuilds the volume from the vertices
// of the first mesh that does.
// WBRE_EQUIV _ZN7rglMesh22recompute_bounding_boxEv: identical operations; target keeps the mesh pointer in rax and the vertex count in rcx, places the bounds-reset stores before the conditional jump, and reloads min/max from memory at the loop back edge, while GCC 5.4 here allocates rdx/r8 and schedules the stores after the branch (block layout/register allocation only) [demoted seed=0x14c25f5a29d57fb: run #21 (float): written pages differ: target_only=['0x30000000'] ours_only=[]]
inline void rglMesh::recompute_bounding_box()
{
    rglMesh *mesh = this;
    f_394.a.x = 100000000.0f;
    f_394.a.y = 100000000.0f;
    f_394.a.z = 100000000.0f;
    f_394.b.x = -100000000.0f;
    f_394.b.y = -100000000.0f;
    f_394.b.z = -100000000.0f;
    f_394.r = 0.0f;
    f_394.c.x = 0.0f;
    f_394.c.y = 0.0f;
    f_394.c.z = 0.0f;
    if (!mesh->has_own_faces)
    {
        do
        {
            mesh = mesh->base_mesh;
        } while (!mesh->has_own_faces);
    }

    std::vector<rglMesh_vertex> const &verts = mesh->mesh_vertices;
    size_t count = verts.size();
    if (count != 0)
    {
        unsigned int i = 0;
        do
        {
            rglTrueVec3 const &v = verts[i].a;
            if (v.x < f_394.a.x)
                f_394.a.x = v.x;
            if (v.y < f_394.a.y)
                f_394.a.y = v.y;
            if (v.z < f_394.a.z)
                f_394.a.z = v.z;
            if (v.x > f_394.b.x)
                f_394.b.x = v.x;
            if (v.y > f_394.b.y)
                f_394.b.y = v.y;
            if (v.z > f_394.b.z)
                f_394.b.z = v.z;
            i++;
        } while (i < count);
        if (f_394.b.x >= f_394.a.x)
        {
            f_394.c.x = (f_394.a.x + f_394.b.x) * 0.5f;
            f_394.c.y = (f_394.a.y + f_394.b.y) * 0.5f;
            f_394.c.z = (f_394.a.z + f_394.b.z) * 0.5f;
            float dx = f_394.b.x - f_394.c.x;
            float dy = f_394.b.y - f_394.c.y;
            float dz = f_394.b.z - f_394.c.z;
            f_394.r = sqrtf(dx * dx + dy * dy + dz * dz);
        }
    }
}

// WBRE_EQUIV _ZNK7rglMesh20compute_bounding_boxER7rglVec3S1_b: same base-mesh walk, 1e7/-1e7 seeds and per-vertex min/max over the frame-transformed (flag) or raw vertex, with the target's minss/maxss NaN semantics (min/max operand order); only GCC's register allocation and block order differ (block layout/codegen only)
// Expands [min, max] (both seeded outside every possible coordinate) over the
// vertices of the first mesh in the base chain that has faces of its own; with
// `flag` the vertices are taken through this mesh's placement frame.
inline void rglMesh::compute_bounding_box(rglVec3 &min, rglVec3 &max, bool flag) const
{
    min.x = 10000000.0f;
    min.y = 10000000.0f;
    min.z = 10000000.0f;
    max.x = -10000000.0f;
    max.y = -10000000.0f;
    max.z = -10000000.0f;

    rglMesh const *mesh = this;
    if (!mesh->has_own_faces)
    {
        do
        {
            mesh = mesh->base_mesh;
        } while (!mesh->has_own_faces);
    }

    std::vector<rglMesh_vertex> const &verts = mesh->mesh_vertices;
    size_t count = verts.size();
    if (count != 0)
    {
        unsigned int i = 0;
        do
        {
            rglTrueVec3 const &v = verts[i].a;
            rglVec3 p;
            p.x = v.x;
            p.y = v.y;
            p.z = v.z;
            if (flag)
                p = f_278.transform_to_parent(p);
            min.x = min.x < p.x ? min.x : p.x;
            min.y = min.y < p.y ? min.y : p.y;
            min.z = min.z < p.z ? min.z : p.z;
            max.x = max.x > p.x ? max.x : p.x;
            max.y = max.y > p.y ? max.y : p.y;
            max.z = max.z > p.z ? max.z : p.z;
            i++;
        } while (i < count);
    }
}

#endif