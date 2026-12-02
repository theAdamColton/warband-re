// Reconstructed Yes_no_window: a game window with inline overrides
// for full_screen and deactivate.

#ifndef WBRE_YES_NO_WINDOW_H
#define WBRE_YES_NO_WINDOW_H

#include "basic_game.h"
#include "game_window.h"
#include "rgl_window_manager.h"

class Yes_no_window : public Game_window
{
  public:
    bool full_screen()
    {
        return false;
    }

    void deactivate()
    {
        rgl_window_manager.m_18 = 0;
        basic_game.m_81d1 = 0;
        rgl_window_manager.m_4e99 = 1;
    }
};

#endif
