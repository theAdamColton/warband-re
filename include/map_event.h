// Inline definitions for Map_event (the class layout lives in game.h); like
// language_manager_text.h, most users never include this.

#ifndef WBRE_MAP_EVENT_H
#define WBRE_MAP_EVENT_H

#include "game.h"

#include <math.h>

inline void Map_event::_rgl_construct_obj()
{
    f14 = 0;
    m_18.clear();
    vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
    f_e8 = 0;
    f_b0 = 0.0f;
    f_b4 = 0.0f;
    float zero = 0.0f;
    float angle = (float)((int)((vc_rand_seed >> 0x10) & 0x7fff) % 15817) / 15817.0f * (float)(M_PI * 2);
    float s, c;
    sincosf(angle, &s, &c);
    f_cc = 0.3f;
    f_d0 = -10000.0f;
    f_128 = -1;
    f_c4 = s * zero + c;
    f_c0 = zero * c - s;
}

#endif // WBRE_MAP_EVENT_H