#ifndef WBRE_CONTROLS_WINDOW_H
#define WBRE_CONTROLS_WINDOW_H

#include "../src/rgl/rgl_string.h"
#include "game_window.h"
#include "rgl_window_manager.h"

class Controls_window : public Game_window
{
  public:
    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        m_659 = true;
        rgl_window_manager.clear_all();
    }

  private:
    char pad_8[0x18];    // 0x08
    rglString m_20;      // 0x20
    rglString m_b8;      // 0xb8
    char pad_150[0x509]; // 0x150
    bool m_659;          // 0x659
};

#endif
