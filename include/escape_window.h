#ifndef WBRE_ESCAPE_WINDOW_H
#define WBRE_ESCAPE_WINDOW_H

#include "game.h"
#include "game_screen.h"
#include "game_window.h"
#include "language_manager.h"
#include "presentation_container.h"
#include "rgl_window_manager.h"
#include "save_game.h"
#include "../src/rgl/rgl_keys.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_widget.h"

extern void *cur_presentation_container;

class Escape_window : public Game_window
{
  public:
    ~Escape_window()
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

    // WBRE_EQUIV _ZN13Escape_window5checkEf: identical tick/event chain, save-flag branch, difficulty
    // running-average arithmetic and window ids; the target schedules each inlined
    // rglWidget_base::get_event store of the masked events word before the shift while ours shifts
    // first (2 bytes per guard), and the float chain differs in register allocation, scheduling and
    // constant-pool order only.
    void check(float dt)
    {
        m_presentation.tick(dt);

        int save_flag = 0;
        bool quit = false;
        if (m_1a8->get_event((rglWindow_event)0x10000))
        {
            save_flag = 1;
            quit = true;
        }
        else if (m_1c8 != 0 && m_1c8->get_event((rglWindow_event)0x10000))
        {
            save_flag = 0;
            quit = true;
        }
        if (quit)
        {
            // Fold the option-slider difficulty into the running average; the
            // 0x1a8 button saves the game before unloading, the 0x1c8 button
            // does not.
            Game *game = cur_game;
            float scale = game->field_778 != 0 ? 0.75f : 1.0f;
            float value = (rgl_config.m_at_0x84 - 0.5f) * 0.15f + 1.0f;
            value = value * scale;
            value = value * (1.0f - (float)rgl_config.m_at_0x48 * 0.09f);
            value = value * (1.0f - (float)rgl_config.m_at_0x4c * 0.15f);
            float wpn = (float)(rgl_config.m_at_0x54 - 2) * 0.15f + 1.0f;
            float pow_ = (float)(rgl_config.m_at_0x58 - 2) * 0.2f + 1.0f;
            value = value * wpn;
            value = value * pow_;
            if (rgl_config.m_at_0x7c == 1)
                value = value * 1.2f;
            float w = ((float)rgl_config.lance_difficulty * 0.05f + 0.95f) * value;
            w = w * ((float)rgl_config.m_at_0x50 * 0.05f + 0.9f);
            float old_avg = game->field_144b4;
            float old_total = game->field_144b8;
            float now = (float)(long)rgl_cur_msec[0] / 100000.0f;
            float elapsed = now - game->field_144bc;
            game->field_144bc = now;
            int rating = (int)(w * 100.01f);
            float total = elapsed + old_total;
            game->field_144b8 = total;
            game->field_144b4 = ((float)rating * elapsed + old_avg * old_total) / total;
            if (save_flag != 0)
            {
                save_current_game(-1, 0);
                if (cur_game != 0)
                {
                    delete cur_game;
                    cur_game = 0;
                }
            }
            else
            {
                delete game;
                cur_game = 0;
            }
            game_screen.set_active_window(4);
            return;
        }

        if (m_1b0->get_event((rglWindow_event)0x10000))
        {
            Game_window *window = game_screen.window(0xd);
            *(int *)((char *)window + 0x1c) = 5;
            game_screen.set_active_window(0xd);
            return;
        }

        if (m_1b8 != 0 && m_1b8->get_event((rglWindow_event)0x10000))
        {
            save_current_game(-1, 0);
            int color = -1;
            {
                rglString text("ui_game_saved");
                const rglString &label = language_manager.get_text(text);
                rgl_window_manager.post_message_line(label, color, false);
            }
            game_screen.set_active_window(m_1c);
            return;
        }

        if (m_1c0 != 0 && m_1c0->get_event((rglWindow_event)0x10000))
        {
            Game_window *window = game_screen.window(0x10);
            *(int *)((char *)window + 0x1c) = 5;
            game_screen.set_active_window(0x10);
            return;
        }

        if (m_1a0->get_event((rglWindow_event)0x10000))
        {
            game_screen.set_active_window(m_1c);
            return;
        }

        if ((rgl_keys.down[1] != 0 && rgl_keys.was_down[1] == 0) ||
            (rgl_keys.down[0xf8] != 0 && rgl_keys.was_down[0xf8] == 0))
            game_screen.set_active_window(m_1c);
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
};

#endif