#ifndef WBRE_STARTING_WINDOW_H
#define WBRE_STARTING_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_io.h"

extern "C" unsigned int SDL_GetTicks();
extern int rgl_dont_supress_initial_warnings;

// WBRE_EQUIV _ZN15Starting_windowD0Ev: register allocation/tail-call codegen differs from target
// WBRE_EQUIV _ZN15Starting_windowD1Ev: register allocation/tail-call codegen differs from target
// WBRE_EQUIV _ZN15Starting_windowD2Ev: register allocation/tail-call codegen differs from target

class Starting_window : public Game_window
{
  public:
    ~Starting_window() {}

    void deactivate()
    {
        m_40c = SDL_GetTicks() - m_40c;
        rgl_window_manager.clear_all();
        rgl_log << "loading time: " << m_40c << "\n";
        rgl_dont_supress_initial_warnings = 1;
    }

    bool full_screen()
    {
        return true;
    }

  private:
    char pad_150[0x20]; // 0x150
    rglString m_170;    // 0x170
    char pad_208[0x20]; // 0x208
    rglString m_228;    // 0x228
    rglString m_2c0;    // 0x2c0
    rglString m_358;    // 0x358
    char pad_400[0x1c]; // 0x400
    int m_40c;          // 0x40c
};

#endif
