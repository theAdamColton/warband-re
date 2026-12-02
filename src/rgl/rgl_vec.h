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

    float &operator[](int i)
    {
        return v[i];
    }

    // Rotates by a (radians, counter-clockwise) around the origin.
    void rotate_ccw(float a);
};

#endif
