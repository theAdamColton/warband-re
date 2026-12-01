// rglResource: base class for engine GPU resources (textures, materials,
// shaders, ...). The vtable layout is pinned by the target: the destructor
// slots come first (declaration order), resource_type() after them. The only
// member is the resource name at 0x08; the destructor tail destroys it out
// of line (rglString::~rglString).

#ifndef WBRE_RGL_RESOURCE_H
#define WBRE_RGL_RESOURCE_H

#include "rgl_string.h"

class rglResource
{
  public:
    virtual ~rglResource() {}
    virtual int resource_type()
    {
        return 0;
    }

  private:
    rglString m_name; // 0x08
};

#endif
