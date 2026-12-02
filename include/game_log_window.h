// Game_log_window: the in-game log window. Inherits from Game_window
// (polymorphic base); methods below hide (not override) the base virtuals.

#ifndef WBRE_GAME_LOG_WINDOW_H
#define WBRE_GAME_LOG_WINDOW_H

#include "../src/rgl/rgl_string.h"
#include "game_window.h"
#include "rgl_window_manager.h"

class Game_log_window : public Game_window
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
        create_window(m_8 != 0);
    }

  private:
    void create_window(bool show);

    int m_8; // 0x08
    char pad_c[0x14];
    rglString m_20; // 0x20
    rglString m_b8; // 0xb8
};

#endif
