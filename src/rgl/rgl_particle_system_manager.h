// Particle_system_manager: owns the particle-system instances and creates them
// on demand. The table comes from the module's particle_systems file; the
// engine's eleven named effects are looked up in it by name once it is loaded.

#ifndef WBRE_RGL_PARTICLE_SYSTEM_MANAGER_H
#define WBRE_RGL_PARTICLE_SYSTEM_MANAGER_H

#include "../../include/rgl_math.h"
#include "rgl_io.h"
#include "rgl_resource_manager.h"
#include "rgl_string.h"

class rglParticle_system;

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

    rglParticle_system *create_particle_system_instance(const int &tag, const rglVec3 &pos, const int &owner);
    void fill_particle_system_instance(rglParticle_system *, int, const rglVec3 &);
};

extern Particle_system_manager psys_manager;

#endif