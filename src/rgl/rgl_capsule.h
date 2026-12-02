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
};

#endif
