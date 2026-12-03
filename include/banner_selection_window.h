// Banner_selection_window: the banner selection dialog. Inherits Game_window.

#ifndef WBRE_BANNER_SELECTION_WINDOW_H
#define WBRE_BANNER_SELECTION_WINDOW_H

#include "game_screen.h"
#include "game_window.h"
#include "presentation_container.h"
#include "../src/rgl/rgl_container_widget.h"
#include "rgl_window_manager.h"

extern void *cur_presentation_container;
extern void *cur_game;
extern unsigned long rgl_cur_msec[];

class Banner_selection_window : public Game_window
{
  public:
    ~Banner_selection_window()
    {
        void *old = m_presentation.m_0;
        cur_presentation_container = 0;
        m_presentation.m_8 = old;
        if (old != 0)
            delete old;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    void activate()
    {
        create_window();
    }

    void check(float dt);

    bool full_screen()
    {
        return true;
    }

  private:
    void create_window();

    void *m_150;                           // 0x150
    Presentation_container m_presentation; // 0x158
    rglContainer_widget *m_190;            // 0x190
};

#endif
