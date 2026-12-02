// Reconstructed Character_window: a Game_window that overrides deactivate
// (clears the window manager and destroys its scene) and full_screen (true).

#ifndef WBRE_CHARACTER_WINDOW_H
#define WBRE_CHARACTER_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_scene.h"

class Character_window : public Game_window
{
  public:
    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
        if (scene)
        {
            delete scene;
            scene = 0;
        }
    }

    ~Character_window() {}

  private:
    char pad_150[0x608 - 0x150]; // 0x150
    rglScene *scene;             // 0x608
};

#endif
