// Reconstructed rgl 2D vector.
//
// Value type (no vtable): x at offset 0x00, y at 0x04, trivially copyable as
// one qword.

#ifndef WBRE_RGL_VEC_H
#define WBRE_RGL_VEC_H

#include <cmath>

struct rglVec2
{
    union
    {
        struct
        {
            float x; // 0x00
            float y; // 0x04
        };
        float v[2];
    };

    // Rescales to unit length; a zero vector becomes (0, 1).
#ifndef WBRE_NO_RGL_VEC2_NORMALIZE_DEF
    void normalize()
    {
        float len = sqrtf(x * x + y * y);
        if (len > 0.0f)
        {
            x /= len;
            y /= len;
        }
        else
        {
            x = 0.0f;
            y = 1.0f;
        }
    }
#else
    // Out-of-line form returns the length before scaling.
    float normalize();
#endif

    float &operator[](int i)
    {
        return v[i];
    }

    // Rotates by a (radians, counter-clockwise) around the origin.
    // WBRE_EQUIV _ZN7rglVec210rotate_ccwEf: identical rotation math; differs only in register allocation (xmm4/xmm3 vs xmm3/xmm4 for x/y), load order (this vs stack), and store order (y-then-x vs x-then-y)
    void rotate_ccw(float a)
    {
        float s, c;
        sincosf(a, &s, &c);
        float tmp = x * s + y * c;
        x = c * x - s * y;
        y = tmp;
    }
};

#endif
