// rglProgressbar_widget: progress bar UI widget.

#ifndef WBRE_RGL_PROGRESSBAR_WIDGET_H
#define WBRE_RGL_PROGRESSBAR_WIDGET_H

#include "rgl_widget.h"

class rglProgressbar_widget : public rglWidget_base
{
  public:
    ~rglProgressbar_widget() {}

  private:
    char pad_308[0x20]; // 0x308
    bool m_dirty;       // 0x328
};

#endif
