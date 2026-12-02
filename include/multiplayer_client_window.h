#ifndef WBRE_MULTIPLAYER_CLIENT_WINDOW_H
#define WBRE_MULTIPLAYER_CLIENT_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Multiplayer_client_window : public Game_window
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
