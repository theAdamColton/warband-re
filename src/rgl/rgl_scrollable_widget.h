// rglScrollable_widget, rglTable_widget, rglScrollbar_widget: scrollable UI widgets.

#ifndef WBRE_RGL_SCROLLABLE_WIDGET_H
#define WBRE_RGL_SCROLLABLE_WIDGET_H

#include "rgl_widget.h"

class rglScrollable_widget : public rglWidget_base
{
  public:
    virtual int get_type()
    {
        return 8;
    }
};

class rglTable_widget : public rglScrollable_widget
{
  public:
    virtual int get_type()
    {
        return 0xd;
    }
};

class rglScrollbar_widget : public rglWidget_base
{
  public:
    virtual int get_type()
    {
        return 0xf;
    }
};

#endif
