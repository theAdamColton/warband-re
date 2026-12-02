// rglParticle_system: particle system with particle data and particle management.

#ifndef WBRE_RGL_PARTICLE_SYSTEM_H
#define WBRE_RGL_PARTICLE_SYSTEM_H

class rglParticle;
class rglParticle_data;

class rglParticle_system
{
  public:
    void start_up_particle(rglParticle &p);

    char pad_0[0x18];
    rglParticle_data *m_data; // 0x018
    char pad_0x20[0xfc - 0x20];
    unsigned int m_flags; // 0x0fc bit 0: running
    char pad_0x100[4];
    unsigned int m_0x104;
    char pad_0x108[0x1b0 - 0x108];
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
