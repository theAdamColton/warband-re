// rglLight: a light source in the scene (0x7c bytes; the vector .w slots
// are unused and left uninitialised, as in the original constructor).

#ifndef WBRE_RGL_LIGHT_H
#define WBRE_RGL_LIGHT_H

#include "../../include/rgl_math.h"

class rglLight
{
  public:
    ~rglLight();

    int m_type;                // 0x00 (2: directional)
    rglVec3 m_color;           // 0x04 (rgb; .w unused)
    rglVec3 m_base_color;      // 0x14 colour before the flicker
    rglVec3 m_position;        // 0x24 point-light position
    rglVec3 m_delta;           // 0x34 position delta (script flicker)
    rglVec3 m_direction;       // 0x44 directional light direction
    float m_range;             // 0x54 point-light reach
    float m_atten0;            // 0x58 D3D attenuation
    float m_atten1;            // 0x5c
    float m_atten2;            // 0x60
    float m_theta;             // 0x64 spot cone angles
    float m_phi;               // 0x68
    int m_flags;               // 0x6c bit 0: disabled / half intensity, bit 1: no shadows
    float m_flicker_magnitude; // 0x70
    int m_f_74;                // 0x74
    int m_flicker_interval;    // 0x78 (-1: no flicker)
}; // 0x7c

#endif