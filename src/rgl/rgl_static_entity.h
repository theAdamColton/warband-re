// rglStatic_entity: a static (non-animated) entity in the scene.

#ifndef WBRE_RGL_STATIC_ENTITY_H
#define WBRE_RGL_STATIC_ENTITY_H

#include "rgl_mesh_entity.h"

class rglStatic_entity : public rglMesh_entity
{
  public:
    ~rglStatic_entity() {}

    int entity_type() const
    {
        return 5;
    }
    rglString entity_type_name() const
    {
        return rglString("static_entity");
    }
    int re_plot_body() const
    {
        return 0;
    }
    int plot_individual_body_parts() const
    {
        return 1;
    }
};

#endif
