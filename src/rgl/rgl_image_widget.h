// rglImage_widget: an image UI widget.

#ifndef WBRE_RGL_IMAGE_WIDGET_H
#define WBRE_RGL_IMAGE_WIDGET_H

#include "rgl_widget.h"

class rglImage_widget : public rglWidget_base
{
  public:
    ~rglImage_widget() {}
    virtual int get_type()
    {
        return 4;
    }
};

#endif
