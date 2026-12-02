// rglStrategic_entity: a scene entity with particle systems and body parts.
// Only the layout needed by reconstructed callers is declared here.

#ifndef WBRE_RGL_STRATEGIC_ENTITY_H
#define WBRE_RGL_STRATEGIC_ENTITY_H

#include "rgl_entity.h"

class rglStrategic_entity : public rglEntity
{
  public:
    virtual ~rglStrategic_entity();
    virtual int entity_type() const
    {
        return 9;
    }
    virtual rglString entity_type_name() const
    {
        return rglString("strategic_entity");
    }
    virtual void read(rglIO_Stream &stream)
    {
        rglEntity::read(stream);
    }
    virtual int re_plot_body() const
    {
        return 1;
    }
};

#endif
