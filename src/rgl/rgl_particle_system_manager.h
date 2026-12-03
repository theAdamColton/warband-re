// Particle_system_manager: owns the particle-system instances and creates them
// on demand. Only the interface used by reconstructed callers is declared.

#ifndef WBRE_RGL_PARTICLE_SYSTEM_MANAGER_H
#define WBRE_RGL_PARTICLE_SYSTEM_MANAGER_H

#include "../../include/rgl_math.h"

class rglParticle_system;

class Particle_system_manager
{
  public:
    rglParticle_system *create_particle_system_instance(const int &tag, const rglVec3 &pos, const int &owner);
};

extern Particle_system_manager psys_manager;

#endif
