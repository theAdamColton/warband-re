// rglMesh_lod / rglMeta_mesh destructors (the classes live in rgl_entity.h).
// Inline: rglWindow_manager::clear_all inlines both.

#ifndef WBRE_RGL_MESH_LOD_H
#define WBRE_RGL_MESH_LOD_H

#include "../../include/rgl_containers.h"
#include <algorithm>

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

// Removes mesh from the entity's meta mesh list (swap with the last entry) and
// deletes it.
// WBRE_EQUIV _ZN9rglEntity16remove_meta_meshEP12rglMeta_mesh: the original search loop peels the first element and then counts down remaining elements (ours is a plain indexed loop); same swap-with-last removal and delete
inline void rglEntity::remove_meta_mesh(rglMeta_mesh *mesh)
{
    for (size_t i = 0, n = meta_meshes.size(); i < n; i++)
    {
        if (meta_meshes[i] == mesh)
        {
            meta_meshes[i] = meta_meshes.back();
            meta_meshes.pop_back();
            break;
        }
    }
    if (mesh)
        delete mesh;
}

#endif
