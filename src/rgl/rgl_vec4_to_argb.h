// Packs an rglVec3 (used as an RGBA quad) into a 0xAARRGGBB pixel: each
// component is scaled by 256 and clamped to 255, then alpha<<24 | red<<16 |
// green<<8 | blue.

#ifndef WBRE_RGL_VEC4_TO_ARGB_H
#define WBRE_RGL_VEC4_TO_ARGB_H

#include "../../include/rgl_math.h"

// WBRE_EQUIV _Z16rgl_vec4_to_argbRK7rglVec3: same GCC 5.4, differs only in codegen - register allocation (a/r/g/b land in rcx,rsi,r8,rdx vs target rdx,rsi,rax,rdx) and the blue clamp folds to `b>255` instead of target's `b>254`; behaviourally identical.
inline unsigned int rgl_vec4_to_argb(const rglVec3 &v)
{
    unsigned int a = (unsigned int)(v.w * 256.0f);
    unsigned int r = (unsigned int)(v.x * 256.0f);
    unsigned int g = (unsigned int)(v.y * 256.0f);
    unsigned int b = (unsigned int)(v.z * 256.0f);
    return (a > 254 ? 0xff000000 : a << 24) | (r > 254 ? 0xff0000 : r << 16) | (g > 254 ? 0xff00 : g << 8) |
           (b > 254 ? 0xff : b);
}

#endif
