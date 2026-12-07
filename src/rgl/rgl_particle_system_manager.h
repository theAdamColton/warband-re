// Particle_system_manager: owns the particle-system instances and creates them
// on demand. The table comes from the module's particle_systems file; the
// engine's eleven named effects are looked up in it by name once it is loaded.

#ifndef WBRE_RGL_PARTICLE_SYSTEM_MANAGER_H
#define WBRE_RGL_PARTICLE_SYSTEM_MANAGER_H

#include "../../include/rgl_math.h"
#include <cstring>
#include "rgl_entity.h"
#include "rgl_io.h"
#include "rgl_particle_system.h"
#include "rgl_resource_manager.h"
#include "rgl_string.h"

// The engine's eleven named particle effects, in code order.
static const char *const psys_code_names[11] = {
    "psys_game_rain",           "psys_game_snow",           "psys_game_blood",
    "psys_game_blood_2",        "psys_game_hoof_dust",      "psys_game_hoof_dust_snow",
    "psys_game_hoof_dust_mud",  "psys_game_water_splash_1", "psys_game_water_splash_2",
    "psys_game_water_splash_3", "psys_game_rain",
};

// One entry of the manager's particle-system table: the effect name, the mesh
// name, the loaded mesh and its scalar parameters.
struct Particle_system_entry
{
    rglString m_0;  // 0x00 effect name
    int m_98;       // 0x98
    int m_9c;       // 0x9c
    rglString m_a0; // 0xa0 mesh name
    void *m_138;    // 0x138 loaded mesh
    float f_140;    // 0x140 particle speed
    char pad_144[0x14c - 0x144];
    float f_14c[28]; // 0x14c emitter parameters
    char pad_1bc[4]; // 0x1bc
    float f_1c0;     // 0x1c0 gravity x
    float f_1c4;     // 0x1c4 gravity y
    float f_1c8;     // 0x1c8 gravity z
    char pad_1cc[0x1d0 - 0x1cc];
    float f_1d0; // 0x1d0
    float f_1d4; // 0x1d4 rotation speed in degrees (stored in radians)
    float f_1d8; // 0x1d8
    char pad_1dc[0x1e0 - 0x1dc];

    Particle_system_entry()
    {
        m_138 = 0;
    }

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
    // Definition index of each of the eleven named effects (-1 when the module
    // has none). [2] and [3] are the blood effects an agent falls back to when
    // its skin carries none of its own.
    int code_map[11]; // 0x0c

    ~Particle_system_manager()
    {
        delete[] systems;
    }

    // Reads the module's particle-system file and maps the engine's named
    // effects onto the definitions by name.
    // WBRE_EQUIV _ZN23Particle_system_manager4readER12rglIO_Stream: same virtual reads in the same order at the same offsets, same get_mesh/log calls and same code_map writes; codegen only (the target reloads the vtable of the previous call's returned reference through rdx for 12 of the float reads instead of reloading it from the stream, it keeps the new-array pointer in [rsp] rather than [rsp+8], and it peels the first k=0 iteration of the name map while GCC keeps the two-level loop)
    void read(rglIO_Stream &stream)
    {
        stream >> num_systems;
        if (systems)
        {
            delete[] systems;
            systems = 0;
        }
        systems = new Particle_system_entry[num_systems];
        for (int i = 0; i < num_systems; i++)
        {
            Particle_system_entry &e = systems[i];
            stream >> e.m_0;
            stream >> e.m_98;
            stream >> e.m_a0;
            stream >> e.f_140;
            stream >> e.f_14c[0];
            stream >> e.f_14c[1];
            stream >> e.f_14c[2];
            stream >> e.f_14c[3];
            stream >> e.f_14c[4];
            stream >> e.f_14c[5];
            stream >> e.f_14c[6];
            stream >> e.f_14c[7];
            stream >> e.f_14c[8];
            stream >> e.f_14c[9];
            stream >> e.f_14c[10];
            stream >> e.f_14c[11];
            stream >> e.f_14c[12];
            stream >> e.f_14c[13];
            stream >> e.f_14c[14];
            stream >> e.f_14c[15];
            stream >> e.f_14c[16];
            stream >> e.f_14c[17];
            stream >> e.f_14c[18];
            stream >> e.f_14c[19];
            stream >> e.f_14c[20];
            stream >> e.f_14c[21];
            stream >> e.f_14c[22];
            stream >> e.f_14c[23];
            stream >> e.f_14c[24];
            stream >> e.f_14c[25];
            stream >> e.f_14c[26];
            stream >> e.f_14c[27];
            stream >> e.f_1c0;
            stream >> e.f_1c4;
            stream >> e.f_1c8;
            stream >> e.f_1d0;
            stream >> e.f_1d4;
            e.f_1d4 *= 0.01745329238474369f; // degrees to radians
            stream >> e.f_1d8;
            e.m_138 = rgl_rm.get_mesh(e.m_a0);
        }
        for (int k = 0; k < 11; k++)
        {
            const char *name = psys_code_names[k];
            int found = -1;
            for (int i = 0; i < num_systems; i++)
            {
                if (systems[i].m_0 == name)
                {
                    found = i;
                    break;
                }
            }
            if (found < 0)
                rgl_log << "WARNING: UNABLE TO MAP Particle System CODE: " << name << "\n";
            code_map[k] = found;
        }
    }

    // Creates a live particle system for definition `tag` positioned at
    // `pos`. `owner` lands in the system's 0x1cc field; the definition's
    // emitter parameters are copied over the freshly initialised defaults.
    // WBRE_EQUIV _ZN23Particle_system_manager31create_particle_system_instanceERKiRK7rglVec3S1_: identical guards (both bounds checks kept after operator new), the ~90 default-field stores in the same order, the mesh/material and emitter-parameter copies as the same qword blocks (memcpy of the 0x3c/0x188/0x198 blocks reproduces the target's pad-carrying qword moves), the identity frame at pos copied over 0x148..0x187 and the defl&2 0.0047237873f pair; only codegen differs (register allocation, second-check branch polarity jge vs jl, and store scheduling)
    __attribute__((noinline)) rglParticle_system *
    create_particle_system_instance(const int &tag, const rglVec3 &pos, const int &owner)
    {
        if (tag < 0 || tag >= num_systems)
            return 0;
        rglParticle_system *ps = new rglParticle_system;
        ps->m_data = 0;
        ps->m_data_end = 0;
        ps->m_at_0x28 = 0;
        ps->m_mesh = 0;
        ps->m_entity = 0;
        ps->f_0x1cc = owner;
        ps->m_0x104 = 0;
        ps->f_0x198 = 0.0f;
        ps->f_0x19c = 0.0f;
        ps->f_0x1a0 = 1.0f;
        ps->f_0x1a8 = 1.0f;
        ps->f_0x1ac = 0.0f;
        ps->m_0x1b0 = 0;
        ps->m_0x1b4 = 0;
        ps->m_0x1b8 = 0;
        ps->m_0x100 = 0;
        ps->m_148.x = 1.0f;
        ps->m_148.y = 0.0f;
        ps->m_148.z = 0.0f;
        ps->m_158.x = 0.0f;
        ps->m_158.y = 1.0f;
        ps->m_158.z = 0.0f;
        ps->m_168.x = 0.0f;
        ps->m_168.y = 0.0f;
        ps->m_168.z = 1.0f;
        ps->m_178.x = 0.0f;
        ps->m_178.y = 0.0f;
        ps->m_178.z = 0.0f;
        ps->m_108.x = 1.0f;
        ps->m_108.y = 0.0f;
        ps->m_108.z = 0.0f;
        ps->m_118.x = 0.0f;
        ps->m_118.y = 1.0f;
        ps->m_118.z = 0.0f;
        ps->m_128.x = 0.0f;
        ps->m_128.y = 0.0f;
        ps->m_128.z = 1.0f;
        ps->m_138.x = 0.0f;
        ps->m_138.y = 0.0f;
        ps->m_138.z = 0.0f;
        ps->f_0x188 = 0.0f;
        ps->f_0x18c = 0.0f;
        ps->f_0x190 = 0.0f;
        ps->m_flags = 1;
        ps->f_0xb8 = 1.0f;
        ps->f_0xbc = 0.0f;
        ps->f_0xc0 = 0.0f;
        ps->m_u.x = 0.0f;
        ps->m_u.y = 0.0f;
        ps->m_u.z = 1.0f;
        ps->f_0x8c = 0.5f;
        ps->f_0x90 = 0.5f;
        ps->f_0x3c = 0.0f;
        ps->f_0x40 = 1.0f;
        ps->f_0x44 = 1.0f;
        ps->f_0x48 = 0.0f;
        ps->f_0x4c = 0.0f;
        ps->f_0x50 = 1.0f;
        ps->f_0x54 = 1.0f;
        ps->f_0x58 = 1.0f;
        ps->f_0x5c = 0.0f;
        ps->f_0x60 = 1.0f;
        ps->f_0x64 = 1.0f;
        ps->f_0x68 = 1.0f;
        ps->f_0x6c = 0.0f;
        ps->f_0x70 = 1.0f;
        ps->f_0x74 = 1.0f;
        ps->f_0x78 = 1.0f;
        ps->f_0x7c = 0.0f;
        ps->f_0x80 = 1.0f;
        ps->f_0x84 = 1.0f;
        ps->f_0x88 = 1.0f;
        ps->f_0xd8 = 0.0f;
        ps->f_0xdc = 0.0f;
        ps->f_0xe0 = -9.8f;
        ps->f_0xe8 = 1.0f;
        ps->f_0x94 = 1.0f;
        ps->f_0x98 = 1.0f;
        ps->f_0x9c = 0.0f;
        ps->f_0xa0 = 1.0f;
        ps->f_0xa4 = 0.0f;
        ps->f_0xa8 = 0.0f;
        ps->f_0xac = 1.0f;
        ps->f_0xb0 = 0.0f;
        ps->f_0x34 = 0.0f;
        ps->f_0x30 = 1.0f;
        ps->f_0x38 = 0.5f;
        ps->m_at_0x10 = 0;
        ps->m_tag = -1;
        ps->f_0x1c0 = 0;
        ps->f_0x1c4 = 0;
        ps->f_0x1c8 = 0;
        ps->f_ec = 1.0f;
        ps->f_f0 = 1.0f;
        ps->f_f4 = 1.0f;
        if (tag >= 0 && tag < num_systems)
        {
            Particle_system_entry &e = systems[tag];
            rglMesh *mesh = (rglMesh *)e.m_138;
            if (mesh)
            {
                ps->m_at_0x10 = mesh;
                ps->m_tag = tag;
                ps->m_entity = mesh->material;
                ps->f_0x1ac = e.f_140;
                ps->f_0xb4 = e.f_14c[0];
                ps->f_0x38 = e.f_14c[1];
                ps->f_0xe8 = e.f_14c[2];
                ps->f_0x30 = e.f_14c[3];
                ps->f_0x34 = e.f_14c[4];
                // The 20 emitter parameters (0x160..0x1af) land on the
                // system's 0x3c..0x8b floats as one 80-byte block.
                memcpy(&ps->f_0x3c, &e.f_14c[5], 80);
                int defl = e.m_98;
                ps->m_flags = defl & ~1;
                *reinterpret_cast<float *>(&ps->f_0x1c4) = e.f_1d4;
                *reinterpret_cast<float *>(&ps->f_0x1c8) = e.f_1d8;
                rglMatrix_frame frame;
                frame.identity();
                frame.o = pos;
                *reinterpret_cast<rglMatrix_frame *>(&ps->m_148) = frame;
                // 0x1b0..0x1bf and 0x1c0..0x1cf copy over as 16-byte blocks
                // (each carrying the entry's 4 pad bytes into the system's
                // 0x194 and 0x1a4).
                memcpy(&ps->f_0x188, &e.f_14c[25], 16);
                memcpy(&ps->f_0x198, &e.f_1c0, 16);
                ps->f_0x1a8 = e.f_1d0;
                if (defl & 2)
                {
                    // 0.0047237873f: the target's exact 0x3b9aca00 pair.
                    *reinterpret_cast<float *>(&ps->m_0x1b4) = 0.004723787307739258f;
                    *reinterpret_cast<float *>(&ps->m_0x1b0) = 0.004723787307739258f;
                }
            }
        }
        return ps;
    }

    // Re-initialises an existing particle system for definition `tag`
    // positioned at `pos` (the caller already holds the instance).
    // WBRE_EQUIV _ZN23Particle_system_manager29fill_particle_system_instanceEP18rglParticle_systemiRK7rglVec3: identical guards, ~90 default-field stores in the same order, the same span>>2 * 0x8f5c28f5c28f5c29 m_data_end check, mesh/material and emitter-parameter copies and the identity frame at pos; only codegen differs (the target inverts the span test to jne with an out-of-line store block and jumps back, keeps the entry's defl load earlier, and interleaves the qword emitter copies and pos stores differently)
    __attribute__((noinline)) void fill_particle_system_instance(rglParticle_system *ps, int tag,
                                                                 const rglVec3 &pos)
    {
        if (tag < 0 || tag >= num_systems)
            return;
        Particle_system_entry &e = systems[tag];
        if (e.m_138 == 0)
            return;
        ps->m_mesh = 0;
        ps->m_entity = 0;
        ps->m_0x104 = 0;
        ps->f_0x198 = 0.0f;
        ps->f_0x19c = 0.0f;
        ps->f_0x1a0 = 1.0f;
        ps->f_0x1a8 = 1.0f;
        ps->f_0x1ac = 0.0f;
        ps->m_0x1b0 = 0;
        ps->m_0x1b4 = 0;
        ps->m_0x1b8 = 0;
        ps->m_0x100 = 0;
        ps->m_148.x = 1.0f;
        ps->m_148.y = 0.0f;
        ps->m_148.z = 0.0f;
        ps->m_158.x = 0.0f;
        ps->m_158.y = 1.0f;
        ps->m_158.z = 0.0f;
        ps->m_168.x = 0.0f;
        ps->m_168.y = 0.0f;
        ps->m_168.z = 1.0f;
        ps->m_178.x = 0.0f;
        ps->m_178.y = 0.0f;
        ps->m_178.z = 0.0f;
        ps->m_108.x = 1.0f;
        ps->m_108.y = 0.0f;
        ps->m_108.z = 0.0f;
        ps->m_118.x = 0.0f;
        ps->m_118.y = 1.0f;
        ps->m_118.z = 0.0f;
        ps->m_128.x = 0.0f;
        ps->m_128.y = 0.0f;
        ps->m_128.z = 1.0f;
        ps->m_138.x = 0.0f;
        ps->m_138.y = 0.0f;
        ps->m_138.z = 0.0f;
        ps->f_0x188 = 0.0f;
        ps->f_0x18c = 0.0f;
        ps->f_0x190 = 0.0f;
        ps->m_flags = 1;
        ps->f_0xb8 = 1.0f;
        ps->f_0xbc = 0.0f;
        ps->f_0xc0 = 0.0f;
        ps->m_u.x = 0.0f;
        ps->m_u.y = 0.0f;
        ps->m_u.z = 1.0f;
        ps->f_0x8c = 0.5f;
        ps->f_0x90 = 0.5f;
        ps->f_0x3c = 0.0f;
        ps->f_0x40 = 1.0f;
        ps->f_0x44 = 1.0f;
        ps->f_0x48 = 0.0f;
        ps->f_0x4c = 0.0f;
        ps->f_0x50 = 1.0f;
        ps->f_0x54 = 1.0f;
        ps->f_0x58 = 1.0f;
        ps->f_0x5c = 0.0f;
        ps->f_0x60 = 1.0f;
        ps->f_0x64 = 1.0f;
        ps->f_0x68 = 1.0f;
        ps->f_0x6c = 0.0f;
        ps->f_0x70 = 1.0f;
        ps->f_0x74 = 1.0f;
        ps->f_0x78 = 1.0f;
        ps->f_0x7c = 0.0f;
        ps->f_0x80 = 1.0f;
        ps->f_0x84 = 1.0f;
        ps->f_0x88 = 1.0f;
        ps->f_0xd8 = 0.0f;
        ps->f_0xdc = 0.0f;
        ps->f_0xe0 = -9.8f;
        ps->f_0xe8 = 1.0f;
        ps->f_0x94 = 1.0f;
        ps->f_0x98 = 1.0f;
        ps->f_0x9c = 0.0f;
        ps->f_0xa0 = 1.0f;
        ps->f_0xa4 = 0.0f;
        ps->f_0xa8 = 0.0f;
        ps->f_0xac = 1.0f;
        ps->f_0xb0 = 0.0f;
        ps->f_0x34 = 0.0f;
        ps->f_0x30 = 1.0f;
        ps->f_0x38 = 0.5f;
        ps->m_at_0x10 = 0;
        ps->m_tag = -1;
        ps->f_0x1c0 = 0;
        ps->f_0x1c4 = 0;
        ps->f_0x1c8 = 0;
        ps->f_ec = 1.0f;
        ps->f_f0 = 1.0f;
        ps->f_f4 = 1.0f;
        long long span = (long long)ps->m_data_end - (long long)ps->m_data;
        if ((unsigned long long)((span >> 2) * 0x8f5c28f5c28f5c29LL) != 0)
            ps->m_data_end = ps->m_data;
        ps->m_tag = tag;
        rglMesh *mesh = (rglMesh *)e.m_138;
        ps->m_at_0x10 = mesh;
        if (mesh)
            ps->m_entity = mesh->material;
        ps->f_0x1ac = e.f_140;
        ps->f_0xb4 = e.f_14c[0];
        ps->f_0x38 = e.f_14c[1];
        ps->f_0xe8 = e.f_14c[2];
        ps->f_0x30 = e.f_14c[3];
        ps->f_0x34 = e.f_14c[4];
        // The 20 emitter parameters (0x160..0x1af) land on the
        // system's 0x3c..0x8b floats as one 80-byte block.
        memcpy(&ps->f_0x3c, &e.f_14c[5], 80);
        int defl = e.m_98;
        ps->m_flags = defl & ~1;
        rglMatrix_frame frame;
        frame.identity();
        frame.o = pos;
        *reinterpret_cast<rglMatrix_frame *>(&ps->m_148) = frame;
        *reinterpret_cast<float *>(&ps->f_0x1c4) = e.f_1d4;
        *reinterpret_cast<float *>(&ps->f_0x1c8) = e.f_1d8;
        // 0x1b0..0x1bf and 0x1c0..0x1cf copy over as 16-byte blocks
        // (each carrying the entry's 4 pad bytes into the system's
        // 0x194 and 0x1a4).
        memcpy(&ps->f_0x188, &e.f_14c[25], 16);
        memcpy(&ps->f_0x198, &e.f_1c0, 16);
        ps->f_0x1a8 = e.f_1d0;
        if (defl & 2)
        {
            // 0.0047237873f: the target's exact 0x3b9aca00 pair.
            *reinterpret_cast<float *>(&ps->m_0x1b4) = 0.004723787307739258f;
            *reinterpret_cast<float *>(&ps->m_0x1b0) = 0.004723787307739258f;
        }
    }
};

extern Particle_system_manager psys_manager;

#endif