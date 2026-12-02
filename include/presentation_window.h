// Reconstructed Presentation_window: a full-screen game window that clears
// all windows on deactivate.

#ifndef WBRE_PRESENTATION_WINDOW_H
#define WBRE_PRESENTATION_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Presentation_window : public Game_window
{
  public:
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
