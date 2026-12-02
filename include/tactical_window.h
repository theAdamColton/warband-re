#ifndef WBRE_TACTICAL_WINDOW_H
#define WBRE_TACTICAL_WINDOW_H

#include "game_window.h"

class Tactical_window : public Game_window
{
  public:
    bool full_screen()
    {
        return true;
    }
};

#endif
