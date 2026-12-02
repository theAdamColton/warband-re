// Reconstructed Conversation_window: a game window with two rglString
// members and inline overrides for full_screen/deactivate.

#ifndef WBRE_CONVERSATION_WINDOW_H
#define WBRE_CONVERSATION_WINDOW_H

#include "../src/rgl/rgl_string.h"
#include "game_window.h"
#include "rgl_window_manager.h"

class Conversation_window : public Game_window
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

  private:
    char pad_8[0x18]; // 0x08
    rglString m_20;   // 0x20
    rglString m_b8;   // 0xb8
};

#endif
