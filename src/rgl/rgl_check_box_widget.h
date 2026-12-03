// rglCheck_box_widget: a checkbox widget with a child widget for color delegation.

#ifndef WBRE_RGL_CHECK_BOX_WIDGET_H
#define WBRE_RGL_CHECK_BOX_WIDGET_H

#include "rgl_container_widget.h"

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
            m_child->_vpad42();
    }

  private:
    char pad_3c8[0x3d8 - 0x3c8];
    rglWidget_base *m_child; // 0x3d8
};

inline void rglWidget_base::set_text_color(const unsigned int &c)
{
    color = c;
}

#endif
