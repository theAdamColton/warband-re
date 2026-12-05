// rglMesh_lod / rglMeta_mesh destructors (the classes live in rgl_entity.h).
// Inline: rglWindow_manager::clear_all inlines both.

#ifndef WBRE_RGL_MESH_LOD_H
#define WBRE_RGL_MESH_LOD_H

#include "../../include/rgl_containers.h"
#include <algorithm>

#include "rgl_entity.h"
#include "rgl_mesh_ctor.h"
#include "../../include/rgl_skeleton_frames.h"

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

// WBRE_EQUIV _ZN11rglMesh_lod26transform_matrix_to_parentE15rglMatrix_frame: same per-mesh frame transform and stores, but GCC orders the inlined 3-row matrix products and register allocation differently (1087 vs 1180 bytes)
inline void rglMesh_lod::transform_matrix_to_parent(rglMatrix_frame frame)
{
    for (std::vector<rglMesh *>::iterator p = meshes.begin(); p < meshes.end(); p++)
        (*p)->f_278 = frame.transform_to_parent((*p)->f_278);
}

// WBRE_EQUIV _ZN11rglMesh_lod20insert_mesh_lod_copyERKS_iRK15rglMatrix_frameRKj: same loop, create_copy vs
// inline-constructed mesh branches and add_mesh_aux call; GCC allocates the iterator/params to different
// registers and spills three values instead of two (1795 vs 1872 bytes)
inline void rglMesh_lod::insert_mesh_lod_copy(rglMesh_lod const &src, int a, rglMatrix_frame const &frame,
                                              unsigned int const &b)
{
    for (std::vector<rglMesh *>::const_iterator it = src.meshes.begin(); it < src.meshes.end(); ++it)
    {
        rglMesh *mesh;
        if (a == -1)
        {
            mesh = (*it)->create_copy();
            mesh->f_278 = (*it)->f_278;
        }
        else
        {
            mesh = new rglMesh;
            mesh->material = (*it)->material;
            if (mesh->material)
                mesh->material->f_1a0++;
            mesh->f_278 = (*it)->f_278;
        }
        meshes.push_back(mesh);
        if (a != -1)
            mesh->add_mesh_aux(*it, frame, a, b, false);
    }
}

// Deletes every mesh the entity owns and empties both lists.
// WBRE_EQUIV _ZN9rglEntity12clear_meshesEv: same loops and deletes; the inlined ~rglMeta_mesh (already EQUIV) allocates the lod cursor and the spilled outer index differently (533 vs 541 bytes)
inline void rglEntity::clear_meshes()
{
    if (meshes.size())
    {
        for (size_t i = 0; i < meshes.size(); i++)
            delete meshes[i];
        meshes.clear();
    }
    if (meta_meshes.size())
    {
        for (size_t i = 0; i < meta_meshes.size(); i++)
            if (meta_meshes[i])
                delete meta_meshes[i];
        meta_meshes.clear();
    }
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

inline void rglMesh_lod::deform_to_time(float const &time)
{
    for (std::vector<rglMesh *>::iterator p = meshes.begin(); p < meshes.end(); p++)
    {
        rglMesh *mesh = *p;
        rglMesh *base = mesh;
        while (!base->has_own_faces)
            base = base->base_mesh;
        if (base->deform.count > 0)
        {
            float value = (float)base->deform.data[base->deform.count - 1];
            value = std::min(time, value);
            mesh->deform_time_b = value;
        }
    }
}

#endif
