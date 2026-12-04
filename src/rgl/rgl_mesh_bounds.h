// rglMesh::recompute_bounding_box body.
//
// Inline, like create_copy (rgl_mesh_copy.h): the class declaration in
// rgl_entity.h only declares it, so TUs that never call it (the window
// manager's matte-mesh builder included) keep the out-of-line call site.

#ifndef WBRE_RGL_MESH_BOUNDS_H
#define WBRE_RGL_MESH_BOUNDS_H

#include <cmath>

#include "rgl_entity.h"

// Resets the bounding volume and walks the base-mesh chain (only when this
// mesh has no faces of its own), then rebuilds the volume from the vertices
// of the first mesh that does.
// WBRE_WIP _ZN7rglMesh22recompute_bounding_boxEv: identical operations; target keeps the mesh pointer in rax and the vertex count in rcx, places the bounds-reset stores before the conditional jump, and reloads min/max from memory at the loop back edge, while GCC 5.4 here allocates rdx/r8 and schedules the stores after the branch (block layout/register allocation only) [demoted seed=0x14c25f5a29d57fb: run #21 (float): written pages differ: target_only=['0x30000000'] ours_only=[]]
inline void rglMesh::recompute_bounding_box()
{
    rglMesh *mesh = this;
    if (!mesh->has_own_faces)
    {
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

#endif