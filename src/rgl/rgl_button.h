// rglButton_base: base class for UI buttons.

#ifndef WBRE_RGL_BUTTON_H
#define WBRE_RGL_BUTTON_H

#include "rgl_widget.h"

class rglButton_base : public rglWidget_base
{
  public:
    virtual ~rglButton_base() {}

    virtual bool mark_highlight() const
    {
        return true;
    }

    virtual void hide()
    {
        highlighted = false;
        flags |= 1;
    }

    virtual void disable()
    {
        highlighted = false;
        flags |= 2;
    }
};

#endif
