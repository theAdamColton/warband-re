// rglParticle_system: out-of-line methods.

#include "rgl_particle_system.h"

static void particle_start_up_impl(rglParticle_system *sys, rglParticle &p);

void rglParticle_system::start_up_particle(rglParticle &p)
{
    if (m_0x104)
        return;
    particle_start_up_impl(this, p);
}
