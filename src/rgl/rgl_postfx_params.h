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
    float m_a0;       // 0xa0
    float m_a4;       // 0xa4
    float m_a8;       // 0xa8
    float m_ac;       // 0xac
    float m_b0;       // 0xb0
    float m_b4;       // 0xb4
    float m_b8;       // 0xb8
    float m_bc;       // 0xbc
    float m_c0;       // 0xc0
    float m_c4;       // 0xc4
    float m_c8;       // 0xc8
    float m_cc;       // 0xcc
};

extern rglPostFX_params rgl_selected_postfx_params;

#endif
