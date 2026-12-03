// rglFont: font rendering for UI text.

#ifndef WBRE_RGL_FONT_H
#define WBRE_RGL_FONT_H

#include "rgl_string.h"
#include "rgl_vec.h"

class rglMesh;

class rglFont
{
  public:
    void add_text(const rglString &text, const float &x, const float &size, rglMesh *mesh,
                  const unsigned int &color, const rglVec2 &pos, const rglVec2 &layout, unsigned int flags,
                  const float &opacity);
};

#endif
