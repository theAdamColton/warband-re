// rglPopup: a top-level container widget owned by the window manager.

#ifndef WBRE_RGL_POPUP_H
#define WBRE_RGL_POPUP_H

#include "rgl_container_widget.h"

class rglPopup : public rglContainer_widget
{
  public:
    rglPopup(rglString const &name) : rglContainer_widget(name)
    {
        f_3cc = false;
    }

    virtual ~rglPopup() {}

    virtual bool handle_event(rglWindow_event e);

  private:
    bool f_3cc; // 0x3cc
};

#endif
