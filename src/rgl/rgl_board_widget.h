// rglBoard_widget: a container widget for board-style layouts.

#ifndef WBRE_RGL_BOARD_WIDGET_H
#define WBRE_RGL_BOARD_WIDGET_H

#include "rgl_container_widget.h"

class rglBoard_widget : public rglContainer_widget
{
  public:
    rglBoard_widget(rglString const &name) : rglContainer_widget(name) {}
    virtual ~rglBoard_widget() {}
};

#endif
