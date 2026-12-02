// rglCombo_label_widget: a combo label UI widget.

#ifndef WBRE_RGL_COMBO_LABEL_WIDGET_H
#define WBRE_RGL_COMBO_LABEL_WIDGET_H

#include <vector>

#include "rgl_container_widget.h"

class rglCombo_label_widget : public rglContainer_widget
{
  public:
    ~rglCombo_label_widget() {}

    virtual int get_type()
    {
        return 0xe;
    }

  private:
    char pad_3c8[0x3e8 - 0x3c8];    // 0x3c8
    std::vector<rglString> m_items; // 0x3e8
};

#endif
