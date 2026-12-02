// rglSkeleton_model, rglSkeleton_anim, rglHLSLTechnique: GPU resources.

#ifndef WBRE_RGL_SHADER_EXTRA_H
#define WBRE_RGL_SHADER_EXTRA_H

#include "rgl_resource.h"

class rglSkeleton_model : public rglResource
{
  public:
    virtual int resource_type()
    {
        return 7;
    }
};

class rglSkeleton_anim : public rglResource
{
  public:
    virtual int resource_type()
    {
        return 8;
    }
};

class rglHLSLTechnique : public rglResource
{
  public:
    virtual int resource_type()
    {
        return 9;
    }
};

#endif
