// Free functions: orientation / look-direction math.

#include <math.h>

#include "../../include/rgl_math.h"

// WBRE_EQUIV _Z32get_dir_from_orienation_look_dirRK7rglVec3RKfS1_: same math and
// control flow (a NaN length takes the (0,1) fallback, as in the target); the
// target spills v.x/v.y across the sincosf call and hoists the second sqrtf
// differently (register allocation / scheduling only).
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
    if (len > 1e-10f)
    {
        float inv = 1.0f / len;
        nx = x * inv;
        ny = y * inv;
    }
    else
    {
        nx = 0.0f;
        ny = 1.0f;
    }
    scale = sqrtf(look.y * look.y + look.x * look.x);

    r = look;
    r.x = nx * scale;
    r.y = ny * scale;
    r.w = v.w;
    return r;
}