// rglPostFX_params: post-processing effect parameters. The implicit destructor
// tail-calls rglString::~rglString on the first member.

#ifndef WBRE_RGL_POSTFX_PARAMS_H
#define WBRE_RGL_POSTFX_PARAMS_H

#include "rgl_string.h"

class rglPostFX_params
{
  public:
    ~rglPostFX_params() {}

    rglString m_name; // 0x00 (size 0x98)
    int m_98;         // 0x98
    int m_9c;         // 0x9c
};

#endif
