// rglStrategic_entity out-of-line methods.

#include "rgl_strategic_entity.h"

// WBRE_WIP _ZN19rglStrategic_entityD0Ev: inlines D1 into D0 until full D1 is implemented
// WBRE_WIP _ZN19rglStrategic_entityD1Ev: 2181B complex destructor
// WBRE_WIP _ZN19rglStrategic_entityD2Ev: same as D1

rglStrategic_entity::~rglStrategic_entity() {}

// Deletes every particle system owned by the entity (together with its particle
// array) and empties the owning vector. Defined here rather than inline in the
// header: the target's loop test only comes out with this exact polarity in a
// translation unit that defines the class's key function (its destructor), which
// is this one -- the header on its own picks the inverted compare.
inline void rglStrategic_entity::clear_particle_systems()
{
    if (m_particle_systems.size() != 0)
    {
        for (size_t i = 0; i < m_particle_systems.size(); i++)
        {
            rglParticle_system *ps = m_particle_systems[i];
            if (ps)
            {
                if (ps->m_data)
                    delete ps->m_data;
                delete ps;
            }
        }
        if (m_particle_systems.size() != 0)
            m_particle_systems.clear();
    }
}
