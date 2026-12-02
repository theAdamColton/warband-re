#ifndef WBRE_STARTING_WINDOW_H
#define WBRE_STARTING_WINDOW_H

#include "game_window.h"

class Starting_window : public Game_window
{
  public:
    bool full_screen()
    {
        return true;
    }
};

#endif
