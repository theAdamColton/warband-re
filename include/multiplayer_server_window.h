// Multiplayer_server_window: the multiplayer server window. Inherits Game_window.

#ifndef WBRE_MULTIPLAYER_SERVER_WINDOW_H
#define WBRE_MULTIPLAYER_SERVER_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

extern void *cur_presentation_container;

class Multiplayer_server_window : public Game_window
{
  public:
    ~Multiplayer_server_window()
    {
        void *old = presentation;
        cur_presentation_container = 0;
        presentation_backup = old;
        if (old != 0)
            delete old;
    }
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

    char pad_150[8];           // 0x150
    void *presentation;        // 0x158
    void *presentation_backup; // 0x160
};

#endif
