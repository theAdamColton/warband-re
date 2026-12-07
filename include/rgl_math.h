// Reconstructed rgl vector and frame types (value types, trivially copyable).

#ifndef WBRE_RGL_MATH_H
#define WBRE_RGL_MATH_H

#include <cmath>
#include <math.h>

// Engine 3D vector, 16 bytes: x/y/z plus a fourth float. The size shows in
// rglMatrix_frame (rows 0x10 apart, 0x40 per frame in Basic_game's position
// registers) and in Agent (4 bytes after its facing vector before the next
// member).
// Quaternion in the engine's memory order: the scalar w comes first.
struct rglQuat
{
    union
    {
        struct
        {
            float w; // 0x00
            float x; // 0x04
            float y; // 0x08
            float z; // 0x0c
        };
        float q[4];
    };
};

struct rglVec3
{
    union
    {
        struct
        {
            float x; // 0x00
            float y; // 0x04
            float z; // 0x08
            float w; // 0x0c
        };
        float v[4];
    };

    // Rescales the x/y/z part to unit length; a near-zero vector becomes the
    // unit y axis. Returns the length before scaling.
    float normalize();

    // Rotates the x/y part by a (radians, counter-clockwise) about z.
    // WBRE_EQUIV _ZN7rglVec315rotate_around_zEf: identical rotation math; differs only in operand order of the mul/add pair and the x/y store order (same as rglVec2::rotate_ccw)
    void rotate_around_z(float a)
    {
        float s, c;
        sincosf(a, &s, &c);
        float tmp = x * s + y * c;
        x = c * x - s * y;
        y = tmp;
    }
};

// Component-wise difference of the x/y/z parts (w left unset).
inline rglVec3 operator-(const rglVec3 &a, const rglVec3 &b)
{
    rglVec3 r;
    r.y = a.y - b.y;
    r.x = a.x - b.x;
    r.z = a.z - b.z;
    return r;
}

// Cross product of the x/y/z parts (w left unset).
inline rglVec3 cross(const rglVec3 &a, const rglVec3 &b)
{
    rglVec3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    return r;
}

// Component-wise sum of the x/y/z parts (w left unset).
inline rglVec3 operator+(const rglVec3 &a, const rglVec3 &b)
{
    rglVec3 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    return r;
}

// The x/y/z parts scaled by s (w left unset).
inline rglVec3 operator*(const rglVec3 &a, float s)
{
    rglVec3 r;
    r.x = a.x * s;
    r.y = a.y * s;
    r.z = a.z * s;
    return r;
}

// 3-row basis matrix (rows 0x10 apart), the rotation part of a frame.
struct rglMat3
{
    rglVec3 rot_s; // 0x00 side axis
    rglVec3 rot_f; // 0x10 forward axis
    rglVec3 rot_u; // 0x20 up axis

    // Scales each row in place by the matching component of s
    // (row 0 by s.x, row 1 by s.y, row 2 by s.z). The target calls this
    // out of line from the strategic entity's tick, so it is not inlined.
    __attribute__((noinline)) inline void apply_scale_local(const rglVec3 &s)
    {
        const float *sf = &s.x;
        rot_s.x *= sf[0];
        rot_s.y *= sf[0];
        rot_s.z *= sf[0];
        rot_f.x *= sf[1];
        rot_f.y *= sf[1];
        rot_f.z *= sf[1];
        rot_u.x *= sf[2];
        rot_u.y *= sf[2];
        rot_u.z *= sf[2];
    }

    // Rebuilds an orthonormal basis from the forward axis: rot_f is
    // normalised, rot_s becomes the cross of forward and up, and rot_u the
    // cross of forward and side. A zero-length axis becomes the unit y axis.
    // WBRE_EQUIV _ZN7rglMat312ortogonalizeEv: same normalisation (0 threshold,
    // isnan sqrtf path) and cross products; the target reads the normalised
    // components into temporaries and keeps them in xmm registers across the
    // cross product, while GCC reloads them from this and allocates the
    // scaling registers differently (register allocation only).
    __attribute__((noinline)) void ortogonalize()
    {
        float len2 = rot_f.x * rot_f.x + rot_f.y * rot_f.y + rot_f.z * rot_f.z;
        float len = std::isnan(len2) ? sqrtf(len2) : sqrtf(len2);
        if (len > 0.0f)
        {
            float inv = 1.0f / len;
            rot_f.x *= inv;
            rot_f.y *= inv;
            rot_f.z *= inv;
        }
        else
        {
            rot_f.x = 0.0f;
            rot_f.y = 1.0f;
            rot_f.z = 0.0f;
        }

        rot_s = cross(rot_f, rot_u);

        len2 = rot_s.x * rot_s.x + rot_s.y * rot_s.y + rot_s.z * rot_s.z;
        len = std::isnan(len2) ? sqrtf(len2) : sqrtf(len2);
        if (len > 0.0f)
        {
            float inv = 1.0f / len;
            rot_s.x *= inv;
            rot_s.y *= inv;
            rot_s.z *= inv;
        }
        else
        {
            rot_s.x = 0.0f;
            rot_s.y = 1.0f;
            rot_s.z = 0.0f;
        }

        rot_u = cross(rot_s, rot_f);
    }

    // WBRE_EQUIV _ZN7rglMat315rotate_about_upERKf: identical sincosf inputs and row0/row1 rotation with w cleared; GCC schedules the products/register allocation differently but performs the same stores (the original local array keeps a canary, forced here with stack_protect)
    // Rotates the side/forward axes about the up axis by a (radians).
    __attribute__((stack_protect, noinline)) void rotate_about_up(const float &a)
    {
        float s, c;
        sincosf(a, &s, &c);
        float m00 = rot_s.x, m01 = rot_s.y, m02 = rot_s.z;
        float m10 = rot_f.x, m11 = rot_f.y, m12 = rot_f.z;
        rot_s.x = m00 * c + m10 * s;
        rot_s.y = m01 * c + m11 * s;
        rot_s.z = m02 * c + m12 * s;
        rot_f.x = m10 * c - m00 * s;
        rot_f.y = m11 * c - m01 * s;
        rot_f.z = m12 * c - m02 * s;
        rot_s.w = 0.0f;
        rot_f.w = 0.0f;
    }

    // WBRE_EQUIV _ZN7rglMat320rotate_about_forwardERKf: same sincosf inputs and the same row0/row2 componentwise rotation with w cleared; the target packs the x/y pairs into single stores and schedules the products differently (register allocation/codegen only)
    // Rotates the side/up axes about the forward axis by a (radians).
    __attribute__((stack_protect)) void rotate_about_forward(const float &a)
    {
        float s, c;
        sincosf(a, &s, &c);
        float m00 = rot_s.x, m01 = rot_s.y, m02 = rot_s.z;
        float m20 = rot_u.x, m21 = rot_u.y, m22 = rot_u.z;
        rot_s.x = m00 * c - m20 * s;
        rot_s.y = m01 * c - m21 * s;
        rot_s.z = m02 * c - m22 * s;
        rot_u.x = m20 * c + m00 * s;
        rot_u.y = m21 * c + m01 * s;
        rot_u.z = m22 * c + m02 * s;
        rot_s.w = 0.0f;
        rot_u.w = 0.0f;
    }

    // WBRE_EQUIV _ZN7rglMat317rotate_about_sideERKf: same sincosf inputs and the same row1/row2 componentwise rotation with w cleared; the target packs the x/y pairs into single stores and schedules the products differently (register allocation/codegen only)
    // Rotates the forward/up axes about the side axis by a (radians).
    __attribute__((stack_protect)) void rotate_about_side(const float &a)
    {
        float s, c;
        sincosf(a, &s, &c);
        float m10 = rot_f.x, m11 = rot_f.y, m12 = rot_f.z;
        float m20 = rot_u.x, m21 = rot_u.y, m22 = rot_u.z;
        rot_f.x = m10 * c + m20 * s;
        rot_f.y = m11 * c + m21 * s;
        rot_f.z = m12 * c + m22 * s;
        rot_u.x = m20 * c - m10 * s;
        rot_u.y = m21 * c - m11 * s;
        rot_u.z = m22 * c - m12 * s;
        rot_f.w = 0.0f;
        rot_u.w = 0.0f;
    }

    // A direction given relative to these axes, in parent coordinates.
    rglVec3 transform_to_parent(const rglVec3 &p) const;
    // Axes given relative to these axes, in parent coordinates.
    rglMat3 transform_to_parent(const rglMat3 &c) const;
    // Axes given in parent coordinates, relative to these axes.
    rglMat3 transform_to_local(const rglMat3 &c) const;
};

// Exact 3-component vector (12 bytes, no padding). Distinct from rglVec3
// (16 bytes) which pads to a power of two.
struct rglTrueVec3
{
    float x; // 0x00
    float y; // 0x04
    float z; // 0x08

    // Rescales the vector to unit length; a near-zero vector becomes the unit
    // y axis. Returns the length before scaling.
    float normalize();
};

// Position/orientation frame (a script "position"): three rotation axes and
// the origin, 0x40 bytes.
struct rglMatrix_frame : rglMat3
{
    rglVec3 o; // 0x30 origin

    // This frame applied to a frame given relative to it.
    rglMatrix_frame transform_to_parent(const rglMatrix_frame &child) const;
    // A point given relative to this frame, in parent coordinates.
    rglVec3 transform_to_parent(const rglVec3 &p) const;
    // A point in parent coordinates, relative to this frame.
    rglVec3 transform_to_local(const rglVec3 &p) const;
    // A frame given in parent coordinates, relative to this frame.
    rglMatrix_frame transform_to_local(const rglMatrix_frame &c) const;
    // Full 4x4 (row) matrix product of this frame with c.
    rglMatrix_frame operator*(const rglMatrix_frame &c) const;

    // Unit axes at the origin.
    void identity()
    {
        rot_s.x = 1.0f;
        rot_s.y = 0;
        rot_s.z = 0;
        rot_f.x = 0;
        rot_f.y = 1.0f;
        rot_f.z = 0;
        rot_u.x = 0;
        rot_u.y = 0;
        rot_u.z = 1.0f;
        o.x = 0;
        o.y = 0;
        o.z = 0;
    }
};

#endif
