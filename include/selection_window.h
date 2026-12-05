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

    // WBRE_EQUIV _ZN16Selection_window5checkEf: target speculatively devirtualizes
    // w->get_event() (vtable[0xb8] guard + inlined base body) and schedules the store of
    // the masked events word before the shift; ours shifts first. Identical logic.
    virtual void check(float dt)
    {
        int n = m_19c;
        if (n > 0)
        {
            int sel = -1;
            for (int i = 0; i < m_19c; i++)
            {
                rglWidget_base *w = m_168[i];
                if (w != 0)
                {
                    if (w->get_event((rglWindow_event)0x10000))
                        sel = i;
                }
            }
            if (sel != -1)
            {
                m_198 = sel;
                game_screen.pop_active_window();
            }
        }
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
