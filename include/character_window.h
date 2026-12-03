// Reconstructed Character_window: a Game_window that overrides deactivate
// (clears the window manager and destroys its scene) and full_screen (true).

#ifndef WBRE_CHARACTER_WINDOW_H
#define WBRE_CHARACTER_WINDOW_H

#include "game_window.h"
#include "game.h"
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

    void restore_stats()
    {
        Troop_kind *t = &cur_game->troop_kinds[m_18];
        t->f2dc = f_8f4;
        t->f2e0 = f_8f8;
        int v = f_8fc;
        t->health = f_8f0;
        t->f2e4 = v;
        t->strength = f_8c4;
        t->agility = f_8c8;
        t->f298 = f_8cc;
        t->f29c = f_8d0;
        for (int i = 0; i < 6; i++)
            t->skill_levels[i] = f_900[i];
        for (int i = 0; i < 7; i++)
            t->f2b8[i] = f_8d4[i];
    }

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
