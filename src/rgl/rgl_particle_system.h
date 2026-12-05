// rglParticle_system: particle system with particle data and particle management.

#ifndef WBRE_RGL_PARTICLE_SYSTEM_H
#define WBRE_RGL_PARTICLE_SYSTEM_H

#include "../../include/rgl_math.h"

class rglMesh;
class rglMaterial;
class rglRender_context;
class rglParticle_data;

// One live particle (0x64 bytes; the fields only matter to add_particle_to_mesh).
class rglParticle
{
  public:
    char pad_[0x64];
};

class rglParticle_system
{
  public:
    void start_up_particle(rglParticle &p);
    void render(rglRender_context *ctx);
    // Emits one particle into the mesh, oriented by the given frame.
    void add_particle_to_mesh(rglParticle const &p, rglMatrix_frame &frame, rglMesh *mesh,
                              rglVec3 const &pos);

    rglMesh *m_mesh; // 0x000 the particle mesh, looked up on first use
    void *m_entity;  // 0x008 the system's resource (the mesh lookup key)
    char pad_10[0x8];
    int *m_data;     // 0x018 the particle array (rglParticle elements)
    int *m_data_end; // 0x020 one past the last particle
    char pad_0x28[0xc8 - 0x28];
    rglVec3 m_u; // 0x0c8 the system's up axis
    char pad_0xd8[0xec - 0xd8];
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
