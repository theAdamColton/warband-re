#ifndef WBRE_CREDITS_WINDOW_H
#define WBRE_CREDITS_WINDOW_H

#include "game_window.h"
#include "presentation_container.h"
#include "rgl_sound_manager.h"
#include "rgl_window_manager.h"

extern void *cur_presentation_container;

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
