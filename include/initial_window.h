#ifndef WBRE_INITIAL_WINDOW_H
#define WBRE_INITIAL_WINDOW_H

#include "basic_game.h"
#include "game_screen.h"
#include "game_window.h"
#include "presentation_container.h"
#include "presentation_manager.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_widget.h"

extern void *cur_presentation_container;
extern unsigned char quit_application;
extern int rgl_full_mode_activated;

class Initial_window : public Game_window
{
  public:
    ~Initial_window()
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

    bool full_screen()
    {
        return true;
    }

    // WBRE_EQUIV _ZN14Initial_window5checkEf: identical tick/event chain, global and
    // window-field stores and active-window ids; the target schedules each inlined
    // rglWidget_base::get_event store of the masked events word before the shift while
    // ours shifts first (2 bytes per guard), and only block layout differs.
    void check(float dt)
    {
        m_presentation.tick(dt);

        if (m_1a0 != 0 && m_1a0->get_event((rglWindow_event)0x10000))
        {
            basic_game.mode = 0;
            Game_window *window = game_screen.window(3);
            *(int *)((char *)window + 0x1c) = 4;
            *(int *)((char *)window + 8) = 3;
            *(int *)((char *)window + 0x368) = 0;
            game_screen.set_active_window(3);
            return;
        }

        if (m_1a8 != 0 && m_1a8->get_event((rglWindow_event)0x10000))
        {
            int window_id = m_1f8;
            basic_game.mode = 0;
            Game_window *window = game_screen.window(3);
            *(int *)((char *)window + 8) = 0;
            *(int *)((char *)window + 0x368) = window_id;
            game_screen.set_active_window(3);
            return;
        }

        if (m_1b0 != 0 && m_1b0->get_event((rglWindow_event)0x10000))
        {
            Game_window *window = game_screen.window(3);
            *(int *)((char *)window + 0x1c) = 4;
            *(int *)((char *)window + 8) = 4;
            *(int *)((char *)window + 0x368) = 0;
            game_screen.set_active_window(3);
            return;
        }

        if (m_1b8 != 0 && m_1b8->get_event((rglWindow_event)0x10000))
        {
            basic_game.mode = 0;
            *(int *)((char *)game_screen.window(0x10) + 0x1c) = 4;
            game_screen.set_active_window(0x10);
            return;
        }

        if (m_1c0 != 0 && m_1c0->get_event((rglWindow_event)0x10000))
        {
            Game_window *window = game_screen.window(3);
            *(int *)((char *)window + 0x1c) = 4;
            *(int *)((char *)window + 8) = 2;
            *(int *)((char *)window + 0x368) = 0;
            game_screen.set_active_window(3);
            return;
        }

        if (m_1c8->get_event((rglWindow_event)0x10000))
        {
            *(int *)((char *)game_screen.window(0xd) + 0x1c) = 4;
            game_screen.set_active_window(0xd);
            return;
        }

        if (m_1d0->get_event((rglWindow_event)0x10000))
        {
            *(int *)((char *)game_screen.window(0x17) + 0x1c) = 4;
            game_screen.set_active_window(0x17);
            return;
        }

        if (m_1d8->get_event((rglWindow_event)0x10000))
        {
            if (rgl_full_mode_activated == 0 && presentation_manager.field_18 >= 0)
                game_screen.set_active_window(0x18);
            else
                quit_application = 1;
        }
    }

  private:
    char pad_150[8];                       // 0x150
    Presentation_container m_presentation; // 0x158
    rglWidget_base *m_1a0;                 // 0x1a0
    rglWidget_base *m_1a8;                 // 0x1a8
    rglWidget_base *m_1b0;                 // 0x1b0
    rglWidget_base *m_1b8;                 // 0x1b8
    rglWidget_base *m_1c0;                 // 0x1c0
    rglWidget_base *m_1c8;                 // 0x1c8
    rglWidget_base *m_1d0;                 // 0x1d0
    rglWidget_base *m_1d8;                 // 0x1d8
    char pad_1e0[0x1f8 - 0x1e0];           // 0x1e0
    int m_1f8;                             // 0x1f8
};

#endif
