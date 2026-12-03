// rglResource: base class for engine GPU resources (textures, materials,
// shaders, ...). The vtable layout is pinned by the target: the destructor
// slots come first (declaration order), resource_type() after them. The members
// are the resource name at 0x08 and three ints at 0xa0; the destructor tail destroys it out
// of line (rglString::~rglString).

#ifndef WBRE_RGL_RESOURCE_H
#define WBRE_RGL_RESOURCE_H

#include "rgl_string.h"

class rglResource
{
  public:
    rglResource() : f_a0(0), f_a4(-1), f_a8(0) {}
    virtual ~rglResource() {}
    virtual int resource_type()
    {
        return 0;
    }

  public:
    rglString m_name; // 0x08
    int f_a0;         // 0xa0
    int f_a4;         // 0xa4
    int f_a8;         // 0xa8 (derived members start in the tail padding at 0xac)
};

#endif
