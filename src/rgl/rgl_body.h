// rglBody: base class for physics bodies.
#ifndef WBRE_RGL_BODY_H
#define WBRE_RGL_BODY_H

#include "rgl_resource.h"

class rglPhysics_object
{
  public:
    virtual ~rglPhysics_object();
};

class rglBody : public rglResource
{
  public:
    virtual ~rglBody()
    {
        if (m_body)
        {
            delete m_body;
            m_body = 0;
        }
    }
    virtual int resource_type()
    {
        return 6;
    }

  private:
    char pad_ac[0xb0 - 0xac];
    rglPhysics_object *m_body; // 0xb0
};

#endif
