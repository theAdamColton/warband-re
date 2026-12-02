// rglImage_button_widget: an image button widget.

#ifndef WBRE_RGL_IMAGE_BUTTON_WIDGET_H
#define WBRE_RGL_IMAGE_BUTTON_WIDGET_H

#include "rgl_button.h"

class rglImage_button_widget : public rglButton_base
{
  public:
    virtual int get_type()
    {
        return 9;
    }
};

#endif
