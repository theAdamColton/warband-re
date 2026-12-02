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

    void restore_stats();

    ~Character_window() {}

  private:
    char pad_150[0x608 - 0x150]; // 0x150
    rglScene *scene;             // 0x608
    char pad_610[0x8c4 - 0x610];
    int f_8c4;
    int f_8c8;
    int f_8cc;
    int f_8d0;
    float f_8d4[7];
    float f_8f0;
    int f_8f4;
    int f_8f8;
    int f_8fc;
    int f_900[6];
};

#endif
