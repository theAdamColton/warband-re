// Reconstructed rgl vector and frame types (value types, trivially copyable).

#ifndef WBRE_RGL_MATH_H
#define WBRE_RGL_MATH_H

// Engine 3D vector, 16 bytes: x/y/z plus a fourth float. The size shows in
// rglMatrix_frame (rows 0x10 apart, 0x40 per frame in Basic_game's position
// registers) and in Agent (4 bytes after its facing vector before the next
// member).
struct rglVec3
{
    float x; // 0x00
    float y; // 0x04
    float z; // 0x08
    float w; // 0x0c

    // Rescales the x/y/z part to unit length; a near-zero vector becomes the
    // unit y axis. The target uses an explicit reciprocal (1.0f / len) plus
    // three multiplies, with a libm sqrtf fallback for NaN inputs.
    void normalize();

    // Rotates the x/y part by a (radians, counter-clockwise) about z.
    void rotate_around_z(float a);
};

// 3-row basis matrix, each row padded to 0x10 (row stride 0x10, a fourth
// column the accessors never touch), e.g. an orientation or scale basis.
struct rglMat3
{
    float m[3][4]; // 0x00

    // Scales each row in place by the matching component of s
    // (row 0 by s.x, row 1 by s.y, row 2 by s.z).
    void apply_scale_local(const rglVec3 &s)
    {
        const float *sf = &s.x;
        m[0][0] *= sf[0];
        m[0][1] *= sf[0];
        m[0][2] *= sf[0];
        m[1][0] *= sf[1];
        m[1][1] *= sf[1];
        m[1][2] *= sf[1];
        m[2][0] *= sf[2];
        m[2][1] *= sf[2];
        m[2][2] *= sf[2];
    }
};

// Exact 3-component vector (12 bytes, no padding). Distinct from rglVec3
// (16 bytes) which pads to a power of two.
struct rglTrueVec3
{
    float x; // 0x00
    float y; // 0x04
    float z; // 0x08
};

// Position/orientation frame (a script "position"): three rotation axes and
// the origin, 0x40 bytes.
struct rglMatrix_frame
{
    rglVec3 rot_s; // 0x00 side axis
    rglVec3 rot_f; // 0x10 forward axis
    rglVec3 rot_u; // 0x20 up axis
    rglVec3 o;     // 0x30 origin

    // This frame applied to a frame given relative to it.
    rglMatrix_frame transform_to_parent(const rglMatrix_frame &child) const;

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
