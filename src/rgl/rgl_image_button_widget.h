// rglImage_button_widget: an image button widget.

#ifndef WBRE_RGL_IMAGE_BUTTON_WIDGET_H
#define WBRE_RGL_IMAGE_BUTTON_WIDGET_H

#include "rgl_button.h"

class rglImage_button_widget : public rglButton_base
{
  public:
    rglImage_button_widget()
    {
        f_318 = false;
        f_31c = 0;
    }

    ~rglImage_button_widget() {}
    virtual int get_type()
    {
        return 9;
    }

    bool f_318; // 0x318
    int f_31c;  // 0x31c
};

#endif
