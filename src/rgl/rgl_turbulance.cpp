// Perlin-style turbulence helpers for the rgl engine.

#include "../../include/rgl_math.h"

// Gradient-noise sample: fills out[0..2] from the position at p[0..2].
void rgl_noise_gradient(float scale, float const *p, float *out);

void rgl_turbulance(float scale, rglVec3 const &p, rglVec3 &out)
{
    out.z = 0.0f;
    out.y = 0.0f;
    out.x = 0.0f;
    if (__builtin_expect(scale == 0.0f, 0))
        return;
    rgl_noise_gradient(scale, &p.x, &out.x);
}
