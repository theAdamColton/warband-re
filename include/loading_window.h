#ifndef WBRE_LOADING_WINDOW_H
#define WBRE_LOADING_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Loading_window : public Game_window
{
  public:
    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    bool full_screen()
    {
        return true;
    }

  private:
    char pad_150[0x38]; // 0x150
    rglString m_188;    // 0x188
    rglString m_220;    // 0x220
    rglString m_2b8;    // 0x2b8
};

#endif
