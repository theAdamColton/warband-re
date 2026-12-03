// rglMesh_lod / rglMeta_mesh destructors (the classes live in rgl_entity.h).
// Inline: rglWindow_manager::clear_all inlines both.

#ifndef WBRE_RGL_MESH_LOD_H
#define WBRE_RGL_MESH_LOD_H

#include "../../include/rgl_containers.h"
#include "rgl_entity.h"

inline rglMesh_lod::~rglMesh_lod()
{
    rgl_delete_elements(meshes);
}

static inline void clear_meshes(rglMesh_lod &lod)
{
    size_t j = 0;
    while (j < lod.meshes.size())
    {
        if (lod.meshes[j] && !lod.meshes[j]->is_shared)
            delete lod.meshes[j];
        lod.meshes[j] = 0;
        j++;
    }
    lod.meshes.clear();
}

// WBRE_EQUIV _ZN12rglMeta_meshD2Ev: see D1
// WBRE_EQUIV _ZN12rglMeta_meshD1Ev: same loops, but the standalone body keeps the lod cursor
// off the end field and allocates registers differently (inlined in clear_all it is close)
inline rglMeta_mesh::~rglMeta_mesh()
{
    for (int i = 0; i < num_lods; i++)
        clear_meshes(lods[i]);
}

#endif
