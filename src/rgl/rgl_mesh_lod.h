// rglMesh_lod: a level-of-detail mesh group (vector of rglMesh*).

#ifndef WBRE_RGL_MESH_LOD_H
#define WBRE_RGL_MESH_LOD_H

#include <vector>

#include "rgl_entity.h"

class rglRender_context;

class rglMesh_lod
{
  public:
    ~rglMesh_lod();

    void render(rglRender_context *ctx, rglMatrix_frame const &frame);

    void deform_to_time(float const &time);

    std::vector<rglMesh *> meshes;
};

#endif
