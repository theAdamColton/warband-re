// rglLight: a light source in the scene.

#ifndef WBRE_RGL_LIGHT_H
#define WBRE_RGL_LIGHT_H

#include "../../include/rgl_math.h"

class rglLight
{
  public:
    ~rglLight();

    int m_type;      // 0x00 (2: directional)
    float m_color_r; // 0x04
    float m_color_g; // 0x08
    float m_color_b; // 0x0c
    char pad_10[0x24 - 0x10];
    rglVec3 m_position; // 0x24
    char pad_34[0x44 - 0x34];
    rglVec3 m_direction; // 0x44
    char pad_54[0x6c - 0x54];
    int m_flags; // 0x6c
};

#endif
