// rglCapsule: a capsule body part (physics collision shape).
#ifndef WBRE_RGL_CAPSULE_H
#define WBRE_RGL_CAPSULE_H

#include "rgl_body_part.h"

class rglIO_Stream;

class rglCapsule : public rglBody_part
{
  public:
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

    rglVec3 local_a; // 0x050 segment ends in the body's own frame
    rglVec3 local_b; // 0x060
    rglVec3 world_a; // 0x070 segment ends in world space
    rglVec3 world_b; // 0x080
    float radius;    // 0x090
};

#endif
