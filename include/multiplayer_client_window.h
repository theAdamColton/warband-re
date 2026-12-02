#ifndef WBRE_MULTIPLAYER_CLIENT_WINDOW_H
#define WBRE_MULTIPLAYER_CLIENT_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Multiplayer_client_window : public Game_window
{
  public:
    ~Multiplayer_client_window() {}
    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    bool full_screen()
    {
        return true;
    }

  private:
    char pad_150[0x70]; // 0x150
    rglString m_1c0;    // 0x1c0
    char pad_258[0x10]; // 0x258
    rglString m_268;    // 0x268
    char pad_300[0x78]; // 0x300
    rglString m_378;    // 0x378
    char pad_410[8];    // 0x410
    rglString m_418;    // 0x418
};

#endif
