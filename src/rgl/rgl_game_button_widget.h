// rglGame_button_widget: a game-specific button widget.

#ifndef WBRE_RGL_GAME_BUTTON_WIDGET_H
#define WBRE_RGL_GAME_BUTTON_WIDGET_H

#include "rgl_button.h"

class rglGame_button_widget : public rglButton_base
{
  public:
    ~rglGame_button_widget() {}
    virtual int get_type()
    {
        return 10;
    }
};

#endif
