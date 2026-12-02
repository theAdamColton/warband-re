// Quit_ads_window: the quit ads window. Inherits Game_window.

#ifndef WBRE_QUIT_ADS_WINDOW_H
#define WBRE_QUIT_ADS_WINDOW_H

#include "game_window.h"
#include "presentation_container.h"
#include "rgl_window_manager.h"

extern void *cur_presentation_container;
extern unsigned char quit_application;
extern unsigned long rgl_cur_msec[];

class Quit_ads_window : public Game_window
{
  public:
    ~Quit_ads_window()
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
            quit_application = 1;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    void activate()
    {
        create_window();
    }

    bool full_screen()
    {
        return true;
    }

  private:
    void create_window();

    char pad_150[8];                       // 0x150
    Presentation_container m_presentation; // 0x158
};

#endif
