// Banner_selection_window: the banner selection dialog. Inherits Game_window.

#ifndef WBRE_BANNER_SELECTION_WINDOW_H
#define WBRE_BANNER_SELECTION_WINDOW_H

#include "game.h"
#include "game_screen.h"
#include "game_window.h"
#include "presentation_container.h"
#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_popup.h"
#include "rgl_window_manager.h"

extern void *cur_presentation_container;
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

    // WBRE_WIP _ZN23Banner_selection_window5checkEf: the original keeps three separate [demoted seed=0x1c40ce7778e79a49: run #37 (m8:0x40fde28=ptr): stop mismatch: target=ret vs ours=fault:0x7]
    // function epilogues (elapsed guard, init path, set_active_window path); GCC tail-merges
    // ours into one shared epilogue, which only changes block layout.
    void check(float dt)
    {
        m_presentation.tick(dt);
        float elapsed = (float)((long)rgl_cur_msec[m_presentation.m_20] - m_presentation.m_28) / 100000.0f;
        if (elapsed > m_presentation.m_30)
        {
            cur_presentation_container = 0;
            m_presentation.m_8 = m_presentation.m_0;
            if (m_presentation.m_38 != 0)
                m_presentation.m_38->clear_all();
            if (cur_game->conv_end != cur_game->conv_begin && *(int *)(cur_game->conv_end - 8) == 0xf)
            {
                int window_id = *(int *)(cur_game->conv_end - 4);
                cur_game->conv_end -= 8;
                m_8 = window_id;
                m_presentation.init((rglPopup *)m_150, window_id, 0);
            }
            else
                game_screen.set_active_window(0x19);
        }
    }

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
