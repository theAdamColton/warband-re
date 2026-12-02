// Reconstructed Terrain_gen_window: the terrain generation editor window.
// Inherits Game_window; adds an rglScene* at 0x2e8 used for terrain preview.

#ifndef WBRE_TERRAIN_GEN_WINDOW_H
#define WBRE_TERRAIN_GEN_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_scene.h"

class Terrain_gen_window : public Game_window
{
  public:
    virtual ~Terrain_gen_window() {}

    void deactivate()
    {
        rgl_window_manager.clear_all();
        delete m_scene;
    }

    bool full_screen()
    {
        return true;
    }

  private:
    char pad_150[0x2e8 - 0x150]; // 0x150
    rglScene *m_scene;           // 0x2e8
    char pad_2f0[0x300 - 0x2f0]; // 0x2f0
};

#endif
