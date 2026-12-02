// rglSphere: a sphere body part (physics collision shape).
#ifndef WBRE_RGL_SPHERE_H
#define WBRE_RGL_SPHERE_H

#include "rgl_body_part.h"

class rglIO_Stream;

class rglSphere : public rglBody_part
{
  public:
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
};

#endif
