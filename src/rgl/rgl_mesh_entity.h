// rglMesh_entity: an entity rendered as a mesh (entity type 1).

#ifndef WBRE_RGL_MESH_ENTITY_H
#define WBRE_RGL_MESH_ENTITY_H

#include "rgl_entity.h"
#include "rgl_string.h"

class rglMesh_entity : public rglEntity
{
  public:
    ~rglMesh_entity() {}
    int entity_type() const
    {
        return 1;
    }
    rglString entity_type_name() const
    {
        return rglString("mesh_entity");
    }
    int re_plot_body() const
    {
        return 0;
    }
    int plot_individual_body_parts() const
    {
        return 0;
    }
};

#endif
