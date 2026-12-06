// rglSphere: a sphere body part (physics collision shape).
#ifndef WBRE_RGL_SPHERE_H
#define WBRE_RGL_SPHERE_H

#include <cmath>

#include "rgl_body_part.h"
#include "rgl_io.h"

class rglSphere : public rglBody_part
{
  public:
    rglSphere() {}
    // WBRE_EQUIV _ZN9rglSphereC2E7rglVec3RKf: see C1
    // WBRE_EQUIV _ZN9rglSphereC1E7rglVec3RKf: the original packs the box corners through integer registers and stores them as qwords
    rglSphere(rglVec3 center, const float &radius)
    {
        m_local_center = center;
        m_center = center;
        m_radius = radius;
        refresh_min_max();
    }
    virtual ~rglSphere() {}
    virtual int body_type() const
    {
        return 0;
    }
    virtual char *type_name()
    {
        return "sphere";
    }
    static void skip_reading(rglIO_Stream &stream);

    virtual void read(rglIO_Stream &stream)
    {
        stream >> m_radius >> m_local_center.x >> m_local_center.y >> m_local_center.z;
        m_center = m_local_center;
        stream >> flags;
        refresh_min_max();
    }

    virtual void write(rglIO_Stream &stream) const
    {
        stream << m_radius << m_local_center.x << m_local_center.y << m_local_center.z;
        stream << flags;
    }

    // WBRE_EQUIV _ZN9rglSphere9set_frameERK15rglMatrix_frame: identical frame transform, component stores and inlined refresh_min_max; GCC 5.4 keeps the component stores as movss instead of merging them into qword pairs and allocates the float temporaries to different SSE registers
    __attribute__((stack_protect)) virtual void set_frame(const rglMatrix_frame &frame)
    {
        rglVec3 c;
        c.z = frame.rot_s.z * m_local_center.x + frame.rot_f.z * m_local_center.y +
              frame.rot_u.z * m_local_center.z + frame.o.z;
        c.y = frame.rot_s.y * m_local_center.x + frame.rot_f.y * m_local_center.y +
              frame.rot_u.y * m_local_center.z + frame.o.y;
        c.x = frame.rot_s.x * m_local_center.x + frame.rot_f.x * m_local_center.y +
              frame.rot_u.x * m_local_center.z + frame.o.x;
        c.w = 0.0f;
        m_center = c;
        refresh_min_max();
    }

    virtual rglBody_part *copy() const
    {
        return new rglSphere(*this);
    }

    virtual void scale_body(const rglVec3 &s)
    {
        m_local_center.x *= s.x;
        m_local_center.y *= s.y;
        m_local_center.z *= s.z;
        m_radius *= fabsf(s.x);
        refresh_min_max();
    }

    // WBRE_EQUIV _ZN9rglSphereaSERKS_: identical copies (field_8, local_center->local+center, radius, flags) and the same devirtualized refresh_min_max guard with box_min_/box_max_ inlined; GCC 5.4 reloads other.m_local_center for the second store and schedules the stores in a different order
    virtual void operator=(const rglSphere &other)
    {
        field_8 = other.field_8;
        m_local_center = other.m_local_center;
        m_center = other.m_local_center;
        m_radius = other.m_radius;
        flags = other.flags;
        refresh_min_max();
    }

    virtual rglVec3 box_min_()
    {
        rglVec3 r;
        r.x = m_center.x - m_radius;
        r.y = m_center.y - m_radius;
        r.z = m_center.z - m_radius;
        r.w = 0.0f;
        return r;
    }

    virtual rglVec3 box_max_()
    {
        rglVec3 r;
        r.x = m_center.x + m_radius;
        r.y = m_center.y + m_radius;
        r.z = m_center.z + m_radius;
        r.w = 0.0f;
        return r;
    }

  private:
    rglVec3 m_local_center; // 0x50
    rglVec3 m_center;       // 0x60
    float m_radius;         // 0x70
};

#endif
