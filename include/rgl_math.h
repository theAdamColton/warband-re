// Reconstructed rgl vector and frame types (value types, trivially copyable).

#ifndef WBRE_RGL_MATH_H
#define WBRE_RGL_MATH_H

// Engine 3D vector, 16 bytes: x/y/z plus a fourth float. The size shows in
// rglMatrix_frame (rows 0x10 apart, 0x40 per frame in Basic_game's position
// registers) and in Agent (4 bytes after its facing vector before the next
// member).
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
    void rotate_around_z(float a);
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
    // (row 0 by s.x, row 1 by s.y, row 2 by s.z).
    void apply_scale_local(const rglVec3 &s)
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

    // A direction given relative to these axes, in parent coordinates.
    rglVec3 transform_to_parent(const rglVec3 &p) const;
    // Axes given relative to these axes, in parent coordinates.
    rglMat3 transform_to_parent(const rglMat3 &c) const;
};

// Exact 3-component vector (12 bytes, no padding). Distinct from rglVec3
// (16 bytes) which pads to a power of two.
struct rglTrueVec3
{
    float x; // 0x00
    float y; // 0x04
    float z; // 0x08

    // Rescales the vector to unit length; a near-zero vector becomes the unit
    // y axis.
    void normalize();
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
