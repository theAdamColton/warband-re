#ifndef WBRE_CREDITS_WINDOW_H
#define WBRE_CREDITS_WINDOW_H

#include "game_window.h"
#include "rgl_sound_manager.h"
#include "rgl_window_manager.h"

class Credits_window : public Game_window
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

    void activate()
    {
        rgl_sound_manager.set_mood(0x400000);
        create_window();
    }

  private:
    void create_window();
};

#endif
