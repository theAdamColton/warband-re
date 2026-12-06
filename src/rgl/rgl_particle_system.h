// rglParticle_system: particle system with particle data and particle management.
// 0x1d0 bytes; the default-field layout below is what
// rglScene::get_empty_burst_particle_system writes into a freshly allocated
// system.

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
    void tick(float const &dt, rglMatrix_frame const &frame);
    void render(rglRender_context *ctx);
    // Emits one particle into the mesh, oriented by the given frame.
    void add_particle_to_mesh(rglParticle const &p, rglMatrix_frame &frame, rglMesh *mesh,
                              rglVec3 const &pos);

    rglMesh *m_mesh;      // 0x000 the particle mesh, looked up on first use
    void *m_entity;       // 0x008 the system's resource (the mesh lookup key)
    void *m_at_0x10;      // 0x010
    int *m_data;          // 0x018 the particle array (rglParticle elements)
    int *m_data_end;      // 0x020 one past the last particle
    void *m_at_0x28;      // 0x028
    float f_0x30;         // 0x030
    float f_0x34;         // 0x034
    float f_0x38;         // 0x038
    float f_0x3c;         // 0x03c
    float f_0x40;         // 0x040
    float f_0x44;         // 0x044
    float f_0x48;         // 0x048
    float f_0x4c;         // 0x04c
    float f_0x50;         // 0x050
    float f_0x54;         // 0x054
    float f_0x58;         // 0x058
    float f_0x5c;         // 0x05c
    float f_0x60;         // 0x060
    float f_0x64;         // 0x064
    float f_0x68;         // 0x068
    float f_0x6c;         // 0x06c
    float f_0x70;         // 0x070
    float f_0x74;         // 0x074
    float f_0x78;         // 0x078
    float f_0x7c;         // 0x07c
    float f_0x80;         // 0x080
    float f_0x84;         // 0x084
    float f_0x88;         // 0x088
    float f_0x8c;         // 0x08c
    float f_0x90;         // 0x090
    float f_0x94;         // 0x094
    float f_0x98;         // 0x098
    float f_0x9c;         // 0x09c
    float f_0xa0;         // 0x0a0
    float f_0xa4;         // 0x0a4
    float f_0xa8;         // 0x0a8
    float f_0xac;         // 0x0ac
    float f_0xb0;         // 0x0b0
    float f_0xb4;         // 0x0b4
    float f_0xb8;         // 0x0b8
    float f_0xbc;         // 0x0bc
    float f_0xc0;         // 0x0c0
    char pad_0xc4[4];     // 0x0c4
    rglVec3 m_u;          // 0x0c8 the system's up axis
    float f_0xd8;         // 0x0d8
    float f_0xdc;         // 0x0dc
    float f_0xe0;         // 0x0e0 gravity (-9.81)
    char pad_0xe4[4];     // 0x0e4
    float f_0xe8;         // 0x0e8
    float f_ec;           // 0x0ec
    float f_f0;           // 0x0f0
    float f_f4;           // 0x0f4
    char pad_0xf8[4];     // 0x0f8
    unsigned int m_flags; // 0x0fc bit 0: running
    unsigned int m_0x100; // 0x100
    unsigned int m_0x104; // 0x104
    rglVec3 m_108;        // 0x108
    rglVec3 m_118;        // 0x118
    rglVec3 m_128;        // 0x128
    rglVec3 m_138;        // 0x138
    rglVec3 m_148;        // 0x148
    rglVec3 m_158;        // 0x158
    rglVec3 m_168;        // 0x168
    rglVec3 m_178;        // 0x178
    float f_0x188;        // 0x188
    float f_0x18c;        // 0x18c
    float f_0x190;        // 0x190
    char pad_0x194[4];    // 0x194
    float f_0x198;        // 0x198
    float f_0x19c;        // 0x19c
    float f_0x1a0;        // 0x1a0
    float f_0x1a4;        // 0x1a4 always 0 (the burst store clears it)
    float f_0x1a8;        // 0x1a8
    float f_0x1ac;        // 0x1ac
    int m_0x1b0;          // 0x1b0
    int m_0x1b4;          // 0x1b4
    int m_0x1b8;          // 0x1b8
    int m_tag;            // 0x1bc (-1: untagged)
    float f_0x1c0;        // 0x1c0 radius used to grow the entity radius
    int f_0x1c4;          // 0x1c4
    int f_0x1c8;          // 0x1c8
    int f_0x1cc;          // 0x1cc copied from the scene's 0x3ec field
}; // 0x1d0

class rglParticle_data
{
  public:
    char pad_0[8];
};

#endif