#ifndef WBRE_SELECTION_WINDOW_H
#define WBRE_SELECTION_WINDOW_H

#include "../src/rgl/rgl_widget.h"
#include "game_screen.h"
#include "game_window.h"
#include "rgl_window_manager.h"

class Selection_window : public Game_window
{
  public:
    ~Selection_window() {}

    virtual bool full_screen()
    {
        return false;
    }

    virtual void deactivate()
    {
        rgl_window_manager.m_4e99 = true;
    }

  protected:
    char pad_150[0x168 - 0x150];
    rglWidget_base *m_168[6];
    int m_198;
    int m_19c;
    char pad_1a0[0x1a8 - 0x1a0];
    rglString m_1a8;
    rglString m_240[6];
};

#endif
