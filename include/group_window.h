#ifndef WBRE_GROUP_WINDOW_H
#define WBRE_GROUP_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_string.h"

class Group_window : public Game_window
{
  public:
    ~Group_window() {}

    bool full_screen()
    {
        return false;
    }

    void deactivate()
    {
        rgl_window_manager.m_4e99 = true;
    }

  protected:
    char pad_150[0x1d0 - 0x150];
    rglString m_1d0;
    char pad_268[0x270 - 0x268];
    rglString m_270;
    rglString m_308[6];
};

#endif
