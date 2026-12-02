// Reconstructed Face_gen_window: the face generation editor window.
// Inherits Game_window; adds an rglScene* at 0x2a0 used for 3D face preview.

#ifndef WBRE_FACE_GEN_WINDOW_H
#define WBRE_FACE_GEN_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_scene.h"

class Face_gen_window : public Game_window
{
  public:
    virtual ~Face_gen_window() {}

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
    char pad_150[0x2a0 - 0x150]; // 0x150
    rglScene *m_scene;           // 0x2a0
    char pad_2a8[0xa10 - 0x2a8]; // 0x2a8
};

#endif
