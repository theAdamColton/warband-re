// Reconstructed Graphics_options_window: inherits all data from Game_window.

#ifndef WBRE_GRAPHICS_OPTIONS_WINDOW_H
#define WBRE_GRAPHICS_OPTIONS_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Graphics_options_window : public Game_window
{
  public:
    virtual ~Graphics_options_window() {}

    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }
};

#endif
