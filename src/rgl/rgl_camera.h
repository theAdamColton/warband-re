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
