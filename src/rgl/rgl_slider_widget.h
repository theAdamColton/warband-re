// rglSlider_widget and rglFill_slider_widget: slider UI widgets.

#ifndef WBRE_RGL_SLIDER_WIDGET_H
#define WBRE_RGL_SLIDER_WIDGET_H

#include "rgl_widget.h"

#include "../../include/rgl_window_manager.h"

class rglSlider_widget : public rglWidget_base
{
  public:
    virtual int get_type()
    {
        return 2;
    }

    ~rglSlider_widget()
    {
        if (__builtin_expect(f_31c == 1, 0))
        {
            rgl_window_manager.m_18 = nullptr;
            f_31c = 0;
            reinterpret_cast<unsigned int *>(this)[54] |= 0x10000;
            reinterpret_cast<int *>(this)[55] |= 0x10000;
        }
    }

  protected:
    int f_314;   // 0x314
    float f_318; // 0x318
    int f_31c;   // 0x31c focus flag (1 = has focus)
    float f_320; // 0x320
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
