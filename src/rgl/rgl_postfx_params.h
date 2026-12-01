// rglPostFX_params: post-processing effect parameters. The implicit destructor
// tail-calls rglString::~rglString on the first member.

#ifndef WBRE_RGL_POSTFX_PARAMS_H
#define WBRE_RGL_POSTFX_PARAMS_H

#include "rgl_string.h"

class rglPostFX_params
{
  private:
    rglString m_name; // 0x00
};

#endif
