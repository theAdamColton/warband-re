// Controls_window: the controls/options window. Lets the player rebind
// controls (click a control's button, then press a key), reset bindings to
// the defaults, and save them to controls.dat.

#ifndef WBRE_CONTROLS_WINDOW_H
#define WBRE_CONTROLS_WINDOW_H

#include "basic_game.h"
#include "game_keys.h"
#include "game_screen.h"
#include "game_window.h"
#include "mission.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_keys.h"
#include "../src/rgl/rgl_scrollable_widget.h"
#include "../src/rgl/rgl_widget.h"

class Controls_window : public Game_window
{
  public:
    virtual ~Controls_window() {}

    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        m_659 = true;
        rgl_window_manager.clear_all();
    }

    // Rebuilt out of line later (separate weak function in the target).
    void refresh_control_buttons();

    // Ticks the running mission (only while hosting), scrolls the control
    // list with the mouse wheel, then either processes a key press while a
    // control awaits rebinding (m_65c >= 0: show the "press a key" hint,
    // bind the last key pressed this frame, cancel on Esc/PageDown) or the
    // control buttons: clicking a button selects its control (m_4c0[i]),
    // the reset button restores the hardcoded default bindings, the other
    // button copies the factory defaults stored in controls 52..103, the
    // done button saves and closes, and the hyperlink button jumps to the
    // window its type/value name.
    // WBRE_EQUIV _ZN15Controls_window5checkEf: identical mission-tick/wheel-scroll/key-rebind/button chain, field offsets and default table; the target lays the cold blocks (wheel scroll, hide path, get_event fallbacks) out at the tail while ours keeps them inline, rotates the binding-clear loop, and orders the inlined get_event mask/store differently
    void check(float dt)
    {
        if (basic_game.mode != 0)
        {
            Mission *mission = cur_mission;
            if (mission != 0)
                mission->tick(dt, true);
        }

        if (rgl_window_manager.m_mouse_wheel != 0)
        {
            rglScrollbar_widget *scrollbar = m_650->f_818[1];
            scrollbar->scroll_up_down((float)rgl_window_manager.m_mouse_wheel);
            scrollbar->add_event((rglWindow_event)0x10000);
        }

        if (m_65c < 0)
        {
            m_590->hide();
        }
        else
        {
            m_590->unhide();
            // The last key pressed this frame (down and not previously down).
            int pressed = -1;
            for (int i = 0; i < 0x100; i++)
                if (rgl_keys.down[i] != 0 && rgl_keys.was_down[i] == 0)
                    pressed = i;
            if (pressed != -1)
            {
                if (pressed != 1 && pressed != 0xf8)
                {
                    // Remove the key from every existing binding, then bind
                    // it as the primary key of the selected control.
                    for (int i = 0; i < 52; i++)
                    {
                        if (game_keys.keys[i][0] == pressed)
                        {
                            game_keys.keys[i][0] = -1;
                            if (game_keys.keys[i][1] == pressed)
                                game_keys.keys[i][1] = -1;
                        }
                        else if (game_keys.keys[i][1] == pressed)
                            game_keys.keys[i][1] = -1;
                    }
                    m_658 = true;
                    game_keys.keys[m_65c][0] = pressed;
                }
                refresh_control_buttons();
                m_65c = -1;
            }
            return;
        }

        for (int i = 0; i < 52; i++)
        {
            rglWidget_base *button = m_320[i];
            if (button != 0 && button->get_event((rglWindow_event)0x10000))
                m_65c = m_4c0[i];
        }

        if (m_178->get_event((rglWindow_event)0x10000))
        {
            // Reset to the hardcoded default bindings.
            for (int i = 0; i < 52; i++)
            {
                game_keys.keys[i][0] = -1;
                game_keys.keys[i][1] = -1;
            }
            game_keys.keys[0][0] = 0x11;
            game_keys.keys[1][0] = 0x1f;
            game_keys.keys[2][0] = 0x1e;
            game_keys.keys[3][0] = 0x20;
            game_keys.keys[4][0] = 0x21;
            game_keys.keys[4][1] = 0xf3;
            game_keys.keys[5][0] = 0x39;
            game_keys.keys[5][1] = 0xf0;
            game_keys.keys[6][0] = 0xe0;
            game_keys.keys[6][1] = 0xfd;
            game_keys.keys[7][0] = 0xe1;
            game_keys.keys[7][1] = 0xfc;
            game_keys.keys[8][0] = 0x12;
            game_keys.keys[8][1] = 0xf2;
            game_keys.keys[9][0] = 0x2d;
            game_keys.keys[9][1] = 0xf5;
            game_keys.keys[10][0] = 0x4f;
            game_keys.keys[11][0] = 0x50;
            game_keys.keys[12][0] = 0x51;
            game_keys.keys[13][0] = 0x4b;
            game_keys.keys[14][0] = 0xee;
            game_keys.keys[14][1] = 0xfa;
            game_keys.keys[15][0] = 0xef;
            game_keys.keys[15][1] = 0xfb;
            game_keys.keys[16][0] = 0x22;
            game_keys.keys[16][1] = 0xf1;
            game_keys.keys[17][0] = 0x2b;
            game_keys.keys[18][0] = 0xf;
            game_keys.keys[18][1] = 0xf9;
            game_keys.keys[19][0] = 0x2a;
            game_keys.keys[19][1] = 0xfe;
            game_keys.keys[20][0] = 0x29;
            game_keys.keys[21][0] = 0x13;
            game_keys.keys[21][1] = 0xff;
            game_keys.keys[22][0] = 0xe;
            game_keys.keys[23][0] = 0x3b;
            game_keys.keys[24][0] = 0x3c;
            game_keys.keys[25][0] = 0x3d;
            game_keys.keys[26][0] = 0x3e;
            game_keys.keys[27][0] = 0x3f;
            game_keys.keys[28][0] = 0x40;
            game_keys.keys[29][0] = 0xb;
            game_keys.keys[30][0] = 2;
            game_keys.keys[31][0] = 3;
            game_keys.keys[32][0] = 4;
            game_keys.keys[33][0] = 5;
            game_keys.keys[34][0] = 6;
            game_keys.keys[35][0] = 7;
            game_keys.keys[36][0] = 8;
            game_keys.keys[37][0] = 9;
            game_keys.keys[38][0] = 0xa;
            game_keys.keys[39][0] = 0xd;
            game_keys.keys[40][0] = 0xc;
            game_keys.keys[41][0] = 0x14;
            game_keys.keys[42][0] = 0x15;
            game_keys.keys[43][0] = 0x2e;
            game_keys.keys[44][0] = 0x17;
            game_keys.keys[45][0] = 0x19;
            game_keys.keys[46][0] = 0x10;
            game_keys.keys[46][1] = 0xf4;
            game_keys.keys[47][0] = 0x26;
            game_keys.keys[48][0] = 0x58;
            game_keys.keys[49][0] = 0x2c;
            game_keys.keys[50][0] = 0x41;
            game_keys.keys[51][0] = 0x42;
            m_658 = true;
            refresh_control_buttons();
        }

        if (m_170->get_event((rglWindow_event)0x10000))
        {
            // Restore the factory defaults kept in controls 52..103.
            for (int i = 0; i < 52; i++)
            {
                game_keys.keys[i][0] = game_keys.keys[i + 52][0];
                game_keys.keys[i][1] = game_keys.keys[i + 52][1];
            }
            m_658 = false;
            refresh_control_buttons();
        }

        if (m_168->get_event((rglWindow_event)0x10000))
        {
            if (m_658)
                game_keys.save_controls();
            m_659 = true;
            game_screen.set_active_window(m_1c);
        }

        if (!m_659 && m_158 != 0 && m_158->get_event((rglWindow_event)0x10000))
        {
            // The hyperlink that was clicked: its target window id and the
            // window whose "previous window" field to update live in the
            // widget's 0x3f0/0x3f4 fields.
            char *widget = (char *)m_158;
            int from = *(int *)(widget + 0x3f0);
            int to = *(int *)(widget + 0x3f4);
            *(int *)((char *)game_screen.m_windows[from] + 0x1c) =
                *(int *)((char *)game_screen.m_windows[to] + 0x1c);
            game_screen.set_active_window(to);
            return;
        }
    }

  private:
    char pad_150[0x8];           // 0x150
    rglWidget_base *m_158;       // 0x158 hyperlink widget
    char pad_160[0x8];           // 0x160
    rglWidget_base *m_168;       // 0x168 done button
    rglWidget_base *m_170;       // 0x170 restore-defaults button
    rglWidget_base *m_178;       // 0x178 reset-to-defaults button
    char pad_180[0x320 - 0x180]; // 0x180
    rglWidget_base *m_320[52];   // 0x320 one button per control
    int m_4c0[52];               // 0x4c0 control id per button
    rglWidget_base *m_590;       // 0x590 "press a key" hint widget
    char pad_598[0x650 - 0x598]; // 0x598 (0x5f0: 9 button text widgets)
    rglScrollable_widget *m_650; // 0x650 scrollable control list
    bool m_658;                  // 0x658 bindings changed since save
    bool m_659;                  // 0x659
    int m_65c;                   // 0x65c control awaiting a key (-1: none)
};

#endif