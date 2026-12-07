// rglNumber_box: a number-input widget that delegates value/event handling
// to a sub-widget.

#ifndef WBRE_RGL_NUMBER_BOX_H
#define WBRE_RGL_NUMBER_BOX_H

#include "rgl_container_widget.h"
#include "rgl_text_box.h"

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

    // The target speculatively devirtualizes m_widget->get_value_i() and get_event()
    // (vtable-slot guard against the inherited rglWidget_base body), so m_widget is typed
    // as a class that only overrides set_value_i.
    virtual int get_value_i()
    {
        return m_widget->get_value_i();
    }

    virtual bool get_event(rglWindow_event e)
    {
        return m_widget->get_event(e);
    }
    virtual bool handle_event(rglWindow_event e);

    char pad_3cc[0x3d0 - 0x3cc];
    rglText_box *m_widget;         // 0x3d0
    rglWidget_base *m_button_up;   // 0x3d8
    rglWidget_base *m_button_down; // 0x3e0
    bool m_pressed;                // 0x3e8
    char pad_3e9[0x3f0 - 0x3e9];
    int m_msec_type;           // 0x3f0
    unsigned long m_last_msec; // 0x3f8
    float m_elapsed;           // 0x400
};

#endif
