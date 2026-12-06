// rglTab_control_widget: a tab-control UI widget.

#ifndef WBRE_RGL_TAB_CONTROL_WIDGET_H
#define WBRE_RGL_TAB_CONTROL_WIDGET_H

#include "rgl_widget.h"

class rglTab_control_widget : public rglWidget_base
{
  public:
    virtual ~rglTab_control_widget() {}
    virtual bool handle_event(rglWindow_event e);

    char pad_314[0x318 - 0x314]; // 0x314
    int f_318;                   // 0x318
    int f_31c;                   // 0x31c
};

#endif
