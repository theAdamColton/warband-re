// rglManifold_body: a manifold physics body part.

#ifndef WBRE_RGL_MANIFOLD_BODY_H
#define WBRE_RGL_MANIFOLD_BODY_H

#include "rgl_body_part.h"

class rglManifold_body : public rglBody_part
{
  public:
    virtual int body_type() const
    {
        return 4;
    }
    virtual char *type_name()
    {
        return "manifold";
    }
    virtual void display(rglRender_context *ctx) {}
};

#endif
