// rglProgressbar_widget: progress bar UI widget.

#ifndef WBRE_RGL_PROGRESSBAR_WIDGET_H
#define WBRE_RGL_PROGRESSBAR_WIDGET_H

#include "../../include/rgl_math.h"
#include "rgl_widget.h"

class rglProgressbar_widget : public rglWidget_base
{
  public:
    ~rglProgressbar_widget() {}

  private:
    unsigned int m_handle_axis; // 0x314
    char pad_318[0x320 - 0x318];
    rglMesh *m_handle_mesh; // 0x320
    bool m_dirty;           // 0x328
    char pad_329[0x32c - 0x329];
    rglVec3 m_scale; // 0x32c
};

#endif
