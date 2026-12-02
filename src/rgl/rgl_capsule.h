// rglCapsule: a capsule body part (physics collision shape).
#ifndef WBRE_RGL_CAPSULE_H
#define WBRE_RGL_CAPSULE_H

#include "rgl_body_part.h"

class rglIO_Stream;

class rglCapsule : public rglBody_part
{
  public:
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

    unsigned long long f_50;  // 0x050
    unsigned long long f_58;  // 0x058
    rglVec3 pos;              // 0x060
    char pad_70[0x90 - 0x70]; // 0x070-0x08f
    float radius;             // 0x090
};

#endif
