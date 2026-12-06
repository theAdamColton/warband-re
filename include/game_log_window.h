// Game_log_window: the in-game log window. Inherits from Game_window
// (polymorphic base); methods below hide (not override) the base virtuals.

#ifndef WBRE_GAME_LOG_WINDOW_H
#define WBRE_GAME_LOG_WINDOW_H

#include "basic_game.h"
#include "credits_window.h"
#include "game.h"
#include "game_screen.h"
#include "game_window.h"
#include "mission.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_keys.h"
#include "../src/rgl/rgl_scrollable_widget.h"
#include "../src/rgl/rgl_widget.h"

class Game_log_window : public Game_window
{
  public:
    ~Game_log_window() {}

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
        create_window(m_8 != 0);
    }

    // WBRE_WIP _ZN15Game_log_window5checkEf: identical tick/event chain, widget offsets, [demoted seed=0x4e38f0cc1fbf7f68: run #15 (float): stop mismatch: target=fault:0x80000bf000000 vs ours=fault:0x80000bf01447c]
    // cur_game/window field stores and active-window ids; the target inlines
    // rglWidget_base::get_event with a specialised 0x10000 mask (store-then-shift) and lays
    // the guards out in cold blocks, so only codegen/scheduling differs.
    // Ticks the running mission (only while hosting), then walks the window's buttons:
    // the two toggle buttons (re)build the log, the scroll area scrolls with the mouse
    // wheel, and each button switches to the window its hyperlink / id names. The last
    // button hands over to the meeting redirector when m_1c is the meeting window id.
    void check(float dt)
    {
        if (basic_game.mode != 0)
        {
            Mission *mission = cur_mission;
            if (mission != 0)
                mission->tick(dt, true);
        }

        if (m_178 != 0 && m_178->get_event((rglWindow_event)0x10000))
            create_window(true);

        if (m_180 != 0 && m_180->get_event((rglWindow_event)0x10000))
            create_window(false);

        if (rgl_window_manager.m_mouse_wheel != 0)
        {
            m_168->f_818[1]->scroll_up_down((float)rgl_window_manager.m_mouse_wheel);
            m_168->f_818[1]->add_event((rglWindow_event)0x10000);
        }

        if (m_158->get_event((rglWindow_event)0x10000) && basic_game.mode == 0)
        {
            // The hyperlink that was clicked: its type and value live in two parallel
            // arrays of the widget, indexed by the widget's current entry.
            char *widget = (char *)m_158;
            int index = *(int *)(widget + 0x394);
            *(int *)((char *)cur_game + 0x1447c) = *(int *)(*(int **)(widget + 0x348) + index);
            *(int *)((char *)cur_game + 0x14480) = *(int *)(*(int **)(widget + 0x360) + index);
            *(int *)((char *)game_screen.m_windows[0x15] + 0x1c) =
                *(int *)((char *)game_screen.m_windows[0x14] + 0x1c);
            game_screen.set_active_window(0x15);
            return;
        }

        if (m_188 != 0 && m_188->get_event((rglWindow_event)0x10000))
        {
            *(int *)((char *)cur_game + 0x1447c) = 1;
            *(int *)((char *)cur_game + 0x14480) = 0;
            *(int *)((char *)game_screen.m_windows[0x15] + 0x1c) =
                *(int *)((char *)game_screen.m_windows[0x14] + 0x1c);
            game_screen.set_active_window(0x15);
            return;
        }

        if (m_190 != 0 && m_190->get_event((rglWindow_event)0x10000))
        {
            *(int *)((char *)cur_game + 0x1447c) = 3;
            *(int *)((char *)cur_game + 0x14480) = 0;
            *(int *)((char *)game_screen.m_windows[0x15] + 0x1c) =
                *(int *)((char *)game_screen.m_windows[0x14] + 0x1c);
            game_screen.set_active_window(0x15);
            return;
        }

        if (m_198 != 0 && m_198->get_event((rglWindow_event)0x10000))
        {
            *(int *)((char *)cur_game + 0x1447c) = 2;
            *(int *)((char *)cur_game + 0x14480) = 0;
            *(int *)((char *)game_screen.m_windows[0x15] + 0x1c) =
                *(int *)((char *)game_screen.m_windows[0x14] + 0x1c);
            game_screen.set_active_window(0x15);
            return;
        }

        if (m_1a0 != 0 && m_1a0->get_event((rglWindow_event)0x10000))
        {
            *(int *)((char *)cur_game + 0x1447c) = 4;
            *(int *)((char *)cur_game + 0x14480) = 0;
            *(int *)((char *)game_screen.m_windows[0x15] + 0x1c) =
                *(int *)((char *)game_screen.m_windows[0x14] + 0x1c);
            game_screen.set_active_window(0x15);
            return;
        }

        if (m_1a8 != 0 && m_1a8->get_event((rglWindow_event)0x10000))
        {
            *(int *)((char *)cur_game + 0x1447c) = 5;
            *(int *)((char *)cur_game + 0x14480) = 0;
            *(int *)((char *)game_screen.m_windows[0x15] + 0x1c) =
                *(int *)((char *)game_screen.m_windows[0x14] + 0x1c);
            game_screen.set_active_window(0x15);
            return;
        }

        if (m_170->get_event((rglWindow_event)0x10000) == 0)
        {
            if (rgl_keys.down[1] != 0)
                return;
            if (rgl_keys.was_down[1] == 0)
                return;
        }

        if (m_1c == 100)
        {
            bool result;
            meeting_redirector.redirect(result);
        }
        else
            game_screen.set_active_window(m_1c);
    }

  private:
    void create_window(bool show);

    char pad_150[8];             // 0x150
    rglWidget_base *m_158;       // 0x158 log hyperlink widget
    char pad_160[8];             // 0x160
    rglScrollable_widget *m_168; // 0x168 log scroll area
    rglWidget_base *m_170;       // 0x170
    rglWidget_base *m_178;       // 0x178
    rglWidget_base *m_180;       // 0x180
    rglWidget_base *m_188;       // 0x188
    rglWidget_base *m_190;       // 0x190
    rglWidget_base *m_198;       // 0x198
    rglWidget_base *m_1a0;       // 0x1a0
    rglWidget_base *m_1a8;       // 0x1a8
};

#endif