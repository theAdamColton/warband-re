// rglCamera: the render camera/frustum used by the scene renderer. The
// layout matches the frustum: flags and six clip planes, then the camera
// frame at +0xc8 and the six projection parameters at +0x108.

#ifndef WBRE_RGL_CAMERA_H
#define WBRE_RGL_CAMERA_H

#include <cstddef>

#include "../../include/rgl_math.h"

// A clip plane: position and normal, 0x20 bytes.
struct rglPlane
{
    rglVec3 pos;    // 0x00
    rglVec3 normal; // 0x10
};

// Row-major 4x4 matrix returned by the camera.
struct rglMatrix
{
    float m[16];
};

class rglCamera
{
  public:
    rglMatrix get_view_matrix() const;
    rglMatrix get_projection_matrix() const;
    void compute_clip_planes();

    char perspective;      // 0x000
    char left_handed;      // 0x001
    char pad_002[2];       // 0x002
    int nplanes;           // 0x004
    rglPlane planes[6];    // 0x008
    rglMatrix_frame frame; // 0x0c8
    float left;            // 0x108
    float right;           // 0x10c
    float top;             // 0x110
    float bottom;          // 0x114
    float nearz;           // 0x118
    float farz;            // 0x11c
};

static_assert(offsetof(rglCamera, nplanes) == 0x004, "rglCamera layout");
static_assert(offsetof(rglCamera, planes) == 0x008, "rglCamera layout");
static_assert(offsetof(rglCamera, frame) == 0x0c8, "rglCamera layout");
static_assert(offsetof(rglCamera, left) == 0x108, "rglCamera layout");
static_assert(offsetof(rglCamera, farz) == 0x11c, "rglCamera layout");
static_assert(sizeof(rglCamera) == 0x120, "rglCamera layout");

static inline float camera_normalize(rglVec3 &v)
{
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len > 1e-10f)
    {
        float inv = 1.0f / len;
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
    }
    else
    {
        v.x = 0.0f;
        v.y = 1.0f;
        v.z = 0.0f;
    }
    return len;
}

static inline rglVec3 camera_mul(const rglVec3 &a, const float &s)
{
    rglVec3 r;
    r.x = a.x * s;
    r.y = a.y * s;
    r.z = a.z * s;
    r.w = 0.0f;
    return r;
}

static inline rglVec3 camera_smul(const float &s, const rglVec3 &a)
{
    rglVec3 r;
    r.x = s * a.x;
    r.y = s * a.y;
    r.z = s * a.z;
    r.w = 0.0f;
    return r;
}

static inline rglVec3 camera_add(const rglVec3 &a, const rglVec3 &b)
{
    rglVec3 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    return r;
}

static inline rglVec3 camera_sub(const rglVec3 &a, const rglVec3 &b)
{
    rglVec3 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    return r;
}

static inline rglVec3 camera_vneg(const rglVec3 &a)
{
    rglVec3 r;
    r.x = -a.x;
    r.y = -a.y;
    r.z = -a.z;
    return r;
}

// WBRE_EQUIV _ZN9rglCamera19compute_clip_planesEv: same reference build_planes logic (all six planes and the four perspective normals, normalised the same way); GCC only differs in load/register scheduling and spills (1772 vs 1756 bytes), first at +0xa
__attribute__((noinline)) inline void rglCamera::compute_clip_planes()
{
    if (perspective)
    {
        nplanes = 6;
        planes[0].pos = frame.o;
        planes[1].pos = frame.o;
        planes[2].pos = frame.o;
        planes[3].pos = frame.o;
        planes[0].normal =
            camera_sub(camera_smul(nearz, camera_vneg(frame.rot_f)), camera_smul(top, frame.rot_u));
        planes[1].normal = camera_add(camera_smul(nearz, frame.rot_f), camera_smul(bottom, frame.rot_u));
        planes[2].normal =
            camera_sub(camera_mul(camera_vneg(frame.rot_s), nearz), camera_mul(frame.rot_u, right));
        planes[3].normal = camera_add(camera_mul(frame.rot_s, nearz), camera_smul(left, frame.rot_u));
        camera_normalize(planes[0].normal);
        planes[1].normal.normalize();
        camera_normalize(planes[2].normal);
        planes[3].normal.normalize();
        planes[4].pos = camera_sub(frame.o, camera_mul(frame.rot_u, farz));
        planes[5].pos = camera_sub(frame.o, camera_smul(nearz, frame.rot_u));
        planes[4].normal = frame.rot_u;
        planes[5].normal = camera_vneg(frame.rot_u);
    }
    else
    {
        nplanes = 6;
        planes[0].pos = camera_add(camera_smul(top, frame.rot_f), frame.o);
        planes[1].pos = camera_add(camera_smul(bottom, frame.rot_f), frame.o);
        planes[2].pos = camera_add(camera_smul(right, frame.rot_s), frame.o);
        planes[3].pos = camera_add(camera_smul(left, frame.rot_s), frame.o);
        planes[4].pos = camera_sub(frame.o, camera_mul(frame.rot_u, farz));
        planes[5].pos = camera_sub(frame.o, camera_mul(frame.rot_u, nearz));
        planes[0].normal = camera_vneg(frame.rot_f);
        planes[1].normal = frame.rot_f;
        planes[2].normal = camera_vneg(frame.rot_s);
        planes[3].normal = frame.rot_s;
        planes[4].normal = frame.rot_u;
        planes[5].normal = camera_vneg(frame.rot_u);
    }
}

// WBRE_EQUIV _ZNK9rglCamera15get_view_matrixEv: same rows and translation (the
// translation is the local-space origin, 0 - frame.o, dotted with each axis);
// GCC builds two 4x4 temporaries through the stack and copies them into the
// return slot, while this stores the matrix directly.
inline rglMatrix rglCamera::get_view_matrix() const
{
    rglVec3 p;
    p.x = 0.0f;
    p.y = 0.0f;
    p.z = 0.0f;
    rglVec3 d = p - frame.o;
    rglMatrix m;
    m.m[0] = frame.rot_s.x;
    m.m[1] = frame.rot_f.x;
    m.m[2] = frame.rot_u.x;
    m.m[3] = 0.0f;
    m.m[4] = frame.rot_s.y;
    m.m[5] = frame.rot_f.y;
    m.m[6] = frame.rot_u.y;
    m.m[7] = 0.0f;
    m.m[8] = frame.rot_s.z;
    m.m[9] = frame.rot_f.z;
    m.m[10] = frame.rot_u.z;
    m.m[11] = 0.0f;
    m.m[12] = frame.rot_s.x * d.x + frame.rot_s.y * d.y + frame.rot_s.z * d.z;
    m.m[13] = frame.rot_f.x * d.x + frame.rot_f.y * d.y + frame.rot_f.z * d.z;
    m.m[14] = frame.rot_u.x * d.x + frame.rot_u.y * d.y + frame.rot_u.z * d.z;
    m.m[15] = 1.0f;
    return m;
}

#endif // WBRE_RGL_CAMERA_H
