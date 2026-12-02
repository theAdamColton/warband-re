#ifndef WBRE_TACTICAL_WINDOW_H
#define WBRE_TACTICAL_WINDOW_H

#include "game.h"
#include "game_window.h"

class Pointer_array
{
  public:
    ~Pointer_array()
    {
        if (start)
            operator delete(start);
    }

    void *start; // 0x00
    void *end;   // 0x08
};

class Tactical_window : public Game_window
{
  public:
    ~Tactical_window() {}
    bool full_screen()
    {
        return true;
    }

  protected:
    char pad_150[0x158 - 0x150]; // 0x150
    Pointer_array widgets;       // 0x158
    char pad_168[0x540 - 0x168]; // 0x168
    rglString m_540;             // 0x540
};

#endif
