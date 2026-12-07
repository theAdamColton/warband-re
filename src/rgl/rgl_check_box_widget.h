// rglCheck_box_widget: a checkbox widget with a child widget for color delegation.

#ifndef WBRE_RGL_CHECK_BOX_WIDGET_H
#define WBRE_RGL_CHECK_BOX_WIDGET_H

#include "rgl_container_widget.h"
#include "rgl_simple_button.h"

class rglCheck_box_widget : public rglContainer_widget
{
  public:
    inline ~rglCheck_box_widget() {}

    void set_text_color(const unsigned int &c)
    {
        rglWidget_base::set_text_color(c);
        if (m_child)
            m_child->set_text_color(c);
    }

    void set_highlight_text_color(const unsigned int &c)
    {
        rglWidget_base::set_highlight_text_color(c);
        if (m_child)
            m_child->set_highlight_text_color(c);
    }

    virtual void set_value_i(int v)
    {
        m_button->set_value_i(v);
        value_i = m_button->get_value_i();
        m_button->field_318 = value_i != 0;
    }

    __attribute__((stack_protect)) virtual rglVec2 set_text(const rglString &text)
    {
        clear_all();
        rglVec2 result = rglWidget_base::set_text(text);
        create_controls();
        return result;
    }

    virtual bool handle_event(rglWindow_event e);

    void create_controls();

  private:
    char pad_3cc[0x3d0 - 0x3cc];
    rglSimple_button *m_button; // 0x3d0
    rglWidget_base *m_child;    // 0x3d8
};

inline void rglWidget_base::set_text_color(const unsigned int &c)
{
    color = c;
}

#endif