// Reconstructed Character_window: a Game_window that overrides full_screen
// to return true. The empty user-provided destructor causes the compiler to
// emit its own D1/D0 symbols (the base's rglString members are destroyed).

#ifndef WBRE_CHARACTER_WINDOW_H
#define WBRE_CHARACTER_WINDOW_H

#include "game_window.h"

class Character_window : public Game_window
{
  public:
    bool full_screen()
    {
        return true;
    }

    ~Character_window() {}
};

#endif
