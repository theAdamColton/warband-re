// Reconstruction of the meta-mesh copy helper whose original translation unit
// saw rglMesh's constructor and create_copy inline.

#include "rgl_resource_manager.h"
#include "rgl_entity.h"
#include "rgl_mesh_copy.h"
#include "rgl_mesh_ctor.h"
#include "rgl_mesh_lod.h"
#include "rgl_string.h"

// WBRE_EQUIV _ZN19rglResource_manager31create_meta_mesh_copy_with_lodsERK9rglStringP11rglMesh_lodib: same meta_mesh
// construction, per-LOD vector resize and shallow/create_copy fill; GCC's exception cleanup inlines ~rglMeta_mesh's
// mesh-clearing loops where the target only emits the member-array teardown (2736 vs 2374 bytes)
rglMeta_mesh *rglResource_manager::create_meta_mesh_copy_with_lods(rglString const &name, rglMesh_lod *lods,
                                                                   int num_lods, bool b)
{
    rglMeta_mesh *meta = new rglMeta_mesh;
    meta->name = name;
    meta->num_lods = num_lods;
    rglMesh_lod *src = lods;
    rglMesh_lod *dst = meta->lods;
    for (int i = 0; i < num_lods; i++, src++, dst++)
    {
        dst->meshes.resize(src->meshes.size());
        for (size_t j = 0; j < src->meshes.size(); j++)
        {
            if (b)
                dst->meshes[j] = src->meshes[j];
            else
                dst->meshes[j] = src->meshes[j]->create_copy();
        }
    }
    return meta;
}
