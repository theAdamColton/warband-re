// rglGame_button_widget: a game-specific button widget.

#ifndef WBRE_RGL_GAME_BUTTON_WIDGET_H
#define WBRE_RGL_GAME_BUTTON_WIDGET_H

#include "rgl_button.h"

class rglGame_button_widget : public rglButton_base
{
  public:
    rglGame_button_widget()
    {
        f_318 = false;
        f_31c = 0;
        f_320 = 1;
    }

    ~rglGame_button_widget() {}
    virtual int get_type()
    {
        return 10;
    }

    bool f_318; // 0x318
    int f_31c;  // 0x31c
    int f_320;  // 0x320
};

#endif
