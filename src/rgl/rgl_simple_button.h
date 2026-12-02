// rglSimple_button: simple button widget.

#ifndef WBRE_RGL_SIMPLE_BUTTON_H
#define WBRE_RGL_SIMPLE_BUTTON_H

#include "rgl_button.h"

class rglSimple_button : public rglButton_base
{
  public:
    virtual int get_type()
    {
        return 1;
    }
};

#endif
