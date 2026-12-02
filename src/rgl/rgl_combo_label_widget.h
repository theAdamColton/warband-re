// rglCombo_label_widget: a combo label UI widget.

#ifndef WBRE_RGL_COMBO_LABEL_WIDGET_H
#define WBRE_RGL_COMBO_LABEL_WIDGET_H

#include "rgl_widget.h"

class rglCombo_label_widget : public rglWidget_base
{
  public:
    virtual int get_type()
    {
        return 0xe;
    }
};

#endif
