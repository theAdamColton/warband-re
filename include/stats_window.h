#ifndef WBRE_STATS_WINDOW_H
#define WBRE_STATS_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Stats_window : public Game_window
{
  public:
    ~Stats_window() {}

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
