// Reconstructed Map_window: a game window that occupies the full screen.
// Inherits from Game_window (vtable + int members + two rglStrings, 0x150
// bytes); adds padding, an rglString at 0x270, and an int at 0x308.

#ifndef WBRE_MAP_WINDOW_H
#define WBRE_MAP_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Map_window : public Game_window
{
  public:
    virtual bool full_screen()
    {
        return true;
    }
    virtual void deactivate()
    {
        rgl_window_manager.clear_all();
        field_308 = -1;
        string_270 = "";
    }

  private:
    char pad_150[0x270 - 0x150]; // 0x150
    rglString string_270;        // 0x270
    int field_308;               // 0x308
};

#endif
