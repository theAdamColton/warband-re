// rglParticle_system: particle system with particle data and particle management.

#ifndef WBRE_RGL_PARTICLE_SYSTEM_H
#define WBRE_RGL_PARTICLE_SYSTEM_H

#include "../../include/rgl_math.h"

class rglParticle;
class rglParticle_data;

class rglParticle_system
{
  public:
    void start_up_particle(rglParticle &p);

    char pad_0[0x8];
    void *m_entity; // 0x008
    char pad_10[0x8];
    int *m_data;     // 0x018
    int *m_data_end; // 0x020 one past the last datum
    char pad_0x28[0xec - 0x28];
    float f_ec; // 0x0ec
    float f_f0; // 0x0f0
    float f_f4; // 0x0f4
    char pad_0xf8[0xfc - 0xf8];
    unsigned int m_flags; // 0x0fc bit 0: running
    char pad_0x100[4];
    unsigned int m_0x104;
    rglVec3 m_108; // 0x108
    rglVec3 m_118; // 0x118
    rglVec3 m_128; // 0x128
    rglVec3 m_138; // 0x138
    rglVec3 m_148; // 0x148
    rglVec3 m_158; // 0x158
    rglVec3 m_168; // 0x168
    rglVec3 m_178; // 0x178
    char pad_0x188[0x1b0 - 0x188];
    int m_0x1b0;
    int m_0x1b4;
    int m_0x1b8;
    int m_tag; // 0x1bc
};

class rglParticle_data
{
  public:
    char pad_0[8];
};

#endif
