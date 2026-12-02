// Multiplayer_server_window: the multiplayer server window. Inherits Game_window.

#ifndef WBRE_MULTIPLAYER_SERVER_WINDOW_H
#define WBRE_MULTIPLAYER_SERVER_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Multiplayer_server_window : public Game_window
{
  public:
    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    void activate()
    {
        create_window();
    }

    bool full_screen()
    {
        return true;
    }

  private:
    void create_window();
};

#endif
