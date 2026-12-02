// rglSlider_widget and rglFill_slider_widget: slider UI widgets.

#ifndef WBRE_RGL_SLIDER_WIDGET_H
#define WBRE_RGL_SLIDER_WIDGET_H

#include "rgl_widget.h"

class rglSlider_widget : public rglWidget_base
{
  public:
    virtual int get_type()
    {
        return 2;
    }
};

class rglFill_slider_widget : public rglSlider_widget
{
  public:
    virtual int get_type()
    {
        return 3;
    }
};

#endif
