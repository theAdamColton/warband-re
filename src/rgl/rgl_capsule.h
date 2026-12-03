// rglCapsule: a capsule body part (physics collision shape).
#ifndef WBRE_RGL_CAPSULE_H
#define WBRE_RGL_CAPSULE_H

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
    static void skip_reading(rglIO_Stream &stream);

    virtual void write(rglIO_Stream &stream) const
    {
        stream << radius << world_a << world_b;
        stream << flags;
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

    // box_max_ not reconstructed yet (register allocation of the z/radius temporaries
    // differs from the target: ours xmm3/xmm1 vs target xmm1/xmm3, 5 bytes).
    virtual rglVec3 box_max_();

    rglVec3 local_a; // 0x050 segment ends in the body's own frame
    rglVec3 local_b; // 0x060
    rglVec3 world_a; // 0x070 segment ends in world space
    rglVec3 world_b; // 0x080
    float radius;    // 0x090
};

#endif
