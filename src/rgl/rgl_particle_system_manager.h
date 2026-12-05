// Particle_system_manager: owns the particle-system instances and creates them
// on demand. Only the interface used by reconstructed callers is declared.

#ifndef WBRE_RGL_PARTICLE_SYSTEM_MANAGER_H
#define WBRE_RGL_PARTICLE_SYSTEM_MANAGER_H

#include "../../include/rgl_math.h"
#include "rgl_string.h"

class rglParticle_system;

// One entry of the manager's particle-system table: the effect name, the mesh
// name, the loaded mesh and its scalar parameters.
struct Particle_system_entry
{
    rglString m_0;  // 0x00
    int m_98;       // 0x98
    int m_9c;       // 0x9c
    rglString m_a0; // 0xa0
    void *m_138;    // 0x138
    float f_140;    // 0x140 particle speed
    char pad_144[0x1c0 - 0x144];
    float f_1c0; // 0x1c0 gravity x
    float f_1c4; // 0x1c4 gravity y
    float f_1c8; // 0x1c8 gravity z
    char pad_1cc[0x1e0 - 0x1cc];

    ~Particle_system_entry()
    {
        m_138 = 0;
    }
};

class Particle_system_manager
{
  public:
    Particle_system_entry *systems; // 0x00 particle-system table
    int num_systems;                // 0x08
    char pad_0c[0x14 - 0x0c];       // 0x0c
    int default_blood_a;            // 0x14 blood effect tag used when a skin has none
    int default_blood_b;            // 0x18 second blood effect tag

    ~Particle_system_manager()
    {
        delete[] systems;
    }

    rglParticle_system *create_particle_system_instance(const int &tag, const rglVec3 &pos, const int &owner);
    void fill_particle_system_instance(rglParticle_system *, int, const rglVec3 &);
};

extern Particle_system_manager psys_manager;

#endif
