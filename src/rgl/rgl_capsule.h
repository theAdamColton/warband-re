// rglCapsule: a capsule body part (physics collision shape).
#ifndef WBRE_RGL_CAPSULE_H
#define WBRE_RGL_CAPSULE_H

#include <cmath>

#include "rgl_body_part.h"
#include "rgl_io.h"

class rglCapsule : public rglBody_part
{
  public:
    // Default-constructs only the base (the capsule members stay unset); used by
    // create_object to allocate a blank capsule that read() later fills in.
    rglCapsule() {}
    // Capsule around the segment a-b; the world copy starts equal to the local one.
    rglCapsule(const rglVec3 &a, const rglVec3 &b, float r)
    {
        radius = r;
        world_a = a;
        world_b = b;
        local_a = a;
        local_b = b;
    }
    virtual ~rglCapsule() {}
    virtual int body_type() const
    {
        return 1;
    }
    virtual char *type_name()
    {
        return "capsule";
    }
    virtual void refresh_min_max() {}
    // Recomputes the local segment ends from the body's world frame.
    // WBRE_EQUIV _ZN10rglCapsule9set_frameERK15rglMatrix_frame: the inlined frame transform is
    // re-scheduled (coefficient loads hoisted, packed 16-byte stores) but computes the same values.
    virtual void set_frame(const rglMatrix_frame &frame)
    {
        rglVec3 a, b;
        a.x = frame.rot_s.x * world_a.x + frame.rot_f.x * world_a.y + frame.rot_u.x * world_a.z + frame.o.x;
        a.y = frame.rot_s.y * world_a.x + frame.rot_f.y * world_a.y + frame.rot_u.y * world_a.z + frame.o.y;
        a.z = frame.rot_s.z * world_a.x + frame.rot_f.z * world_a.y + frame.rot_u.z * world_a.z + frame.o.z;
        b.x = frame.rot_s.x * world_b.x + frame.rot_f.x * world_b.y + frame.rot_u.x * world_b.z + frame.o.x;
        b.y = frame.rot_s.y * world_b.x + frame.rot_f.y * world_b.y + frame.rot_u.y * world_b.z + frame.o.y;
        b.z = frame.rot_s.z * world_b.x + frame.rot_f.z * world_b.y + frame.rot_u.z * world_b.z + frame.o.z;
        a.w = 0.0f;
        b.w = 0.0f;
        local_a = a;
        local_b = b;
        refresh_min_max();
    }

    static void skip_reading(rglIO_Stream &stream);

    // WBRE_WIP _ZN10rglCapsule4readER12rglIO_Stream: identical call sequence/stores/tail-jump; target's
    // allocator spills the chained stream into r12 (3 pushes, no stack adjust) vs our 2 pushes + sub rsp,8
    // (the rglSphere::read target shows our exact pattern); EQUIV unharnessable (virtual calls trap, cov 1/4)
    virtual void read(rglIO_Stream &stream)
    {
        stream >> radius >> world_a.x >> world_a.y >> world_a.z >> world_b.x >> world_b.y >> world_b.z;
        local_a = world_a;
        local_b = world_b;
        stream >> flags;
        refresh_min_max();
    }

    virtual void write(rglIO_Stream &stream) const
    {
        stream << radius << world_a << world_b;
        stream << flags;
    }

    virtual rglBody_part *copy() const
    {
        return new rglCapsule(*this);
    }

    virtual rglBody_part *create_object() const
    {
        return new rglCapsule();
    }

    virtual void operator=(const rglCapsule &other)
    {
        field_8 = other.field_8;
        world_a = other.world_a;
        world_b = other.world_b;
        local_a = world_a;
        local_b = world_b;
        radius = other.radius;
        flags = other.flags;
        refresh_min_max();
    }

    virtual rglVec3 box_min_()
    {
        rglVec3 r;
        r.y = (local_a.y < local_b.y ? local_a.y : local_b.y) - radius;
        r.x = (local_a.x < local_b.x ? local_a.x : local_b.x) - radius;
        r.z = (local_a.z < local_b.z ? local_a.z : local_b.z) - radius;
        r.w = 0.0f;
        return r;
    }

    virtual rglVec3 *box_min();

    virtual rglVec3 *box_max();

    virtual rglVec3 box_max_();

    virtual void scale_body(const rglVec3 &s)
    {
        world_a.x *= s.x;
        world_a.y *= s.y;
        world_a.z *= s.z;
        world_b.x *= s.x;
        world_b.y *= s.y;
        world_b.z *= s.z;
        radius *= fabsf(s.x);
        refresh_min_max();
    }

    rglVec3 local_a; // 0x050 segment ends in the body's own frame
    rglVec3 local_b; // 0x060
    rglVec3 world_a; // 0x070 segment ends in world space
    rglVec3 world_b; // 0x080
    float radius;    // 0x090
};

// WBRE_EQUIV _ZN10rglCapsule7box_maxEv: GCC 5.4 uses thin devirtualization (null-check) + movss stores instead of target's fat devirtualization (address-compare) + stack frame/canary + movq packed stores; 41-byte codegen difference
inline rglVec3 *rglCapsule::box_max()
{
    m_box_max = box_max_();
    return &m_box_max;
}

// WBRE_EQUIV _ZN10rglCapsule7box_minEv: GCC 5.4 uses thin devirtualisation (null-check, no stack canary) + movss stores instead of target's fat devirtualisation (address-compare + canary + packed movq stores); same computed values
inline rglVec3 *rglCapsule::box_min()
{
    m_box_min = box_min_();
    return &m_box_min;
}

// WBRE_EQUIV _ZN10rglCapsule8box_max_Ev: GCC 5.4 register allocator assigns z→xmm3/radius→xmm1 instead of z→xmm1/radius→xmm3 (5-byte diff in register allocation only)
inline rglVec3 rglCapsule::box_max_()
{
    rglVec3 r;
    r.y = (local_a.y > local_b.y ? local_a.y : local_b.y) + radius;
    r.x = (local_a.x > local_b.x ? local_a.x : local_b.x) + radius;
    r.z = (local_a.z > local_b.z ? local_a.z : local_b.z) + radius;
    r.w = 0.0f;
    return r;
}

#endif
