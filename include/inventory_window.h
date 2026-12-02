// Reconstructed Inventory_window: a game window that takes the full screen
// and clears all windows on deactivate.

#ifndef WBRE_INVENTORY_WINDOW_H
#define WBRE_INVENTORY_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Inventory_window : public Game_window
{
  public:
    virtual ~Inventory_window() {}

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
