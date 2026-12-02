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
    inline ~rglHLSLTechnique()
    {
        m_technique = 0;
        m_shadow_technique = 0;
        m_pre_shaded = 0;
        m_hdr = 0;
        m_alpha_test = 0;
        m_alpha_test_shadow = 0;
        m_restored = 0;
    }
    virtual int resource_type()
    {
        return 9;
    }

  private:
    char pad_a0[0x0c];         // 0xa0
    unsigned char m_restored;  // 0xac
    char pad_ad[3];            // 0xad
    int m_flags;               // 0xb0
    int m_technique;           // 0xb4
    int m_shadow_technique;    // 0xb8
    int m_pre_shaded;          // 0xbc
    int m_hdr;                 // 0xc0
    int m_alpha_test;          // 0xc4
    int m_alpha_test_shadow;   // 0xc8
    char pad_cc[0x684 - 0xcc]; // arrays etc
};

#endif
