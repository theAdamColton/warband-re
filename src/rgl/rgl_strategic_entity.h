// rglStrategic_entity: a scene entity with particle systems and body parts.
// Only the layout needed by reconstructed callers is declared here.

#ifndef WBRE_RGL_STRATEGIC_ENTITY_H
#define WBRE_RGL_STRATEGIC_ENTITY_H

#include "rgl_entity.h"
#include "rgl_particle_system.h"

class rglBody_part;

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
    virtual void set_factor_for_all_meshes(const unsigned int &factor);
    virtual void set_factor_alpha_for_all_meshes(const unsigned int &factor);
    virtual void add_particle_system(rglParticle_system *ps)
    {
        m_particle_systems.push_back(ps);
    }
    virtual void clear_particle_systems();
    virtual void stop_particle_systems();
    virtual int get_particle_system_by_tag(int tag)
    {
        int result = -1;
        long n = (long)m_particle_systems.size();
        for (long i = 0; i != n; i++)
            if (m_particle_systems[i]->m_tag == tag)
                result = (int)i;
        return result;
    }
    virtual void add_static_body_part(rglBody_part *part, rglMatrix_frame frame, bool flag);
};

#endif
