// rglText_box and rglText_box_simple: text input widgets.

#ifndef WBRE_RGL_TEXT_BOX_H
#define WBRE_RGL_TEXT_BOX_H

#include "rgl_widget.h"

class rglText_box : public rglWidget_base
{
  public:
    virtual int get_type()
    {
        return 6;
    }
};

class rglText_box_simple : public rglWidget_base
{
  public:
    virtual int get_type()
    {
        return 7;
    }
};

#endif
