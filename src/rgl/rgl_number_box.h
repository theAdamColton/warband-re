// rglNumber_box: a number-input widget that delegates value/event handling
// to a sub-widget.

#ifndef WBRE_RGL_NUMBER_BOX_H
#define WBRE_RGL_NUMBER_BOX_H

#include "rgl_container_widget.h"

class rglNumber_box : public rglContainer_widget
{
  public:
    virtual ~rglNumber_box() {}

    virtual int get_type()
    {
        return 0xb;
    }

    virtual void set_value_i(int v)
    {
        m_widget->set_value_i(v);
    }

    virtual int get_value_i();

    virtual bool get_event(rglWindow_event e);
    virtual bool handle_event(rglWindow_event e);

    char pad_3cc[0x3d0 - 0x3cc];
    rglWidget_base *m_widget; // 0x3d0
};

#endif
