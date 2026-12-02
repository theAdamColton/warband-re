#ifndef WBRE_ESCAPE_WINDOW_H
#define WBRE_ESCAPE_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Escape_window : public Game_window
{
  public:
    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    bool full_screen()
    {
        return true;
    }
};

#endif
