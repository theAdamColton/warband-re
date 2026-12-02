// rglComposite_body: a composite physics body part.

#ifndef WBRE_RGL_COMPOSITE_BODY_H
#define WBRE_RGL_COMPOSITE_BODY_H

#include "rgl_body_part.h"

class rglComposite_body : public rglBody_part
{
  public:
    virtual int body_type() const
    {
        return 3;
    }
    virtual char *type_name()
    {
        return "composite_body";
    }
};

#endif
