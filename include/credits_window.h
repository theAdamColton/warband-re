#ifndef WBRE_CREDITS_WINDOW_H
#define WBRE_CREDITS_WINDOW_H

#include "game_window.h"
#include "game_screen.h"
#include "presentation_container.h"
#include "rgl_sound_manager.h"
#include "rgl_window_manager.h"

extern void *cur_presentation_container;
extern unsigned long rgl_cur_msec[];

class Meeting_redirector
{
  public:
    void redirect(bool &result);
};

extern Meeting_redirector meeting_redirector;

class Credits_window : public Game_window
{
  public:
    ~Credits_window()
    {
        void *old = m_presentation.m_0;
        cur_presentation_container = 0;
        m_presentation.m_8 = old;
        if (old != 0)
            delete old;
    }

    void check(float dt)
    {
        m_presentation.tick(dt);
        float elapsed = (float)((long)rgl_cur_msec[m_presentation.m_20] - m_presentation.m_28) / 100000.0f;
        if (elapsed > m_presentation.m_30)
        {
            if (m_1c == 100)
            {
                bool b;
                meeting_redirector.redirect(b);
            }
            else
                game_screen.set_active_window(m_1c);
        }
    }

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
        rgl_sound_manager.set_mood(0x400000);
        create_window();
    }

  private:
    void create_window();

    char pad_150[8];                       // 0x150
    Presentation_container m_presentation; // 0x158
};

#endif
