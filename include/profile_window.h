// Reconstructed Profile_window: a game window with inline overrides
// for full_screen/deactivate and a single extra rglString member.

#ifndef WBRE_PROFILE_WINDOW_H
#define WBRE_PROFILE_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Profile_window : public Game_window
{
  public:
    virtual ~Profile_window() {}

    virtual void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    virtual bool full_screen()
    {
        return true;
    }

  private:
    char pad_150[0x60]; // 0x150
    rglString m_1b0;    // 0x1b0
};

#endif
