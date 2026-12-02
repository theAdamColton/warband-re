// Reconstructed Quests_window: a Game_window (polymorphic base) that adds no
// members and only overrides full_screen/deactivate. The empty user-provided
// destructor still runs the base's automatic rglString member destruction.
// (User-provided, not defaulted, so the compiler emits its own D1/D0 symbols.)

#ifndef WBRE_QUESTS_WINDOW_H
#define WBRE_QUESTS_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Quests_window : public Game_window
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

    ~Quests_window() {}
};

#endif
