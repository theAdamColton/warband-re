// Free functions: orientation / look-direction math.

#include <math.h>

#include "../../include/rgl_math.h"

// WBRE_WIP _Z32get_dir_from_orienation_look_dirRK7rglVec3RKfS1_: same math [demoted seed=0xdb197c358890c2f6: run #257 (cret#1=-1): return (xmm01) differs: target=0x0 vs ours=0xffffffffffffffff]
// and control flow; the target spills v.x/v.y across the sincosf call and
// hoists the second sqrtf differently, and inverts the 1e-10 branch (register
// allocation / scheduling only).
rglVec3 get_dir_from_orienation_look_dir(const rglVec3 &v, const float &angle, const rglVec3 &look)
{
    float s;
    float c;
    float x;
    float y;
    float len;
    float nx;
    float ny;
    float scale;
    rglVec3 r;

    sincosf(angle, &s, &c);
    x = v.x * s - c * v.y;
    y = c * v.x + s * v.y;
    len = sqrtf(y * y + x * x + 0.0f);
    if (len <= 1e-10f)
    {
        nx = 0.0f;
        ny = 1.0f;
    }
    else
    {
        float inv = 1.0f / len;
        nx = x * inv;
        ny = y * inv;
    }
    scale = sqrtf(look.y * look.y + look.x * look.x);

    r = look;
    r.x = nx * scale;
    r.y = ny * scale;
    r.w = v.w;
    return r;
}