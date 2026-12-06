#ifndef WBRE_LOADING_WINDOW_H
#define WBRE_LOADING_WINDOW_H

#include <stdio.h>

#include "basic_game.h"
#include "game.h"
#include "game_screen.h"
#include "game_window.h"
#include "multiplayer_data.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_widget.h"

class Meeting_redirector
{
  public:
    char m_0;      // 0x00
    char pad_1[3]; // 0x01
    int m_4;       // 0x04
    int m_8;       // 0x08

    void redirect(bool &result);
};

extern Meeting_redirector meeting_redirector;

// WBRE_EQUIV _ZN14Loading_windowD1Ev: only register/scheduling differences (the original keeps
// &m_220 in rbp and lays the vptr store after the &m_2b8 lea; same member/base destruction order).
// WBRE_EQUIV _ZN14Loading_windowD2Ev: same as D1.
// WBRE_EQUIV _ZN14Loading_windowD0Ev: same destroy sequence as D1 followed by operator delete.
class Loading_window : public Game_window
{
  public:
    ~Loading_window() {}

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    // Runs the load step machine; when a step finished, switches to the window the
    // step selected (menu, party, multiplayer, ...). The float parameter is unused.
    void check(float dt)
    {
        rglString text;
        bool done = do_load(m_178, m_17c, text);
        char buf[0x100];
        snprintf(buf, 0x100, "%d", m_178);
        m_158->set_text(text);
        if (done)
        {
            if (m_8 == 0)
            {
                rgl_log << "Switching to menu window...\n";
                cur_game->field_14464 = 0;
                *(int *)((char *)game_screen.m_windows[11] + 0x18) = 0;
                *(int *)((char *)game_screen.m_windows[18] + 0x1c) = 0xb;
                game_screen.set_active_window(0x12);
            }
            else if (m_8 == 1)
            {
                game_screen.set_active_window(6);
            }
            else if (m_8 == 2)
            {
                cur_game->run_game_script(1, 0, 0);
                *(int *)((char *)game_screen.m_windows[29] + 0x1c) =
                    *(int *)((char *)game_screen.m_windows[3] + 0x1c);
                game_screen.set_active_window(0x1d);
            }
            else if (m_8 == 3)
            {
                cur_game->run_game_script(1, 0, 0);
                meeting_redirector.m_4 = -1;
                meeting_redirector.m_0 = 0;
                meeting_redirector.m_8 = 3;
                cur_game->field_14464 = 3;
                bool b;
                meeting_redirector.redirect(b);
            }
            else if (m_8 == 4)
            {
                cur_game->run_game_script(1, 0, 0);
                // The entry count of the 0x118-byte-entry vector at multiplayer_data
                // + 0x8, computed the way the binary does it: (bytes >> 3) times the
                // inverse of 35 modulo 2^64 (exact because the byte count is a
                // multiple of 8 * 35); zero means the vector holds no entry.
                if (basic_game.field_7f6c == 0 ||
                    (((long long)multiplayer_data.m_10 - (long long)multiplayer_data.m_8) >> 3) *
                            0xaf8af8af8af8af8bLL ==
                        0 ||
                    multiplayer_data.m_0 < 0)
                    game_screen.set_active_window(0x19);
                else
                {
                    basic_game.mode = 1;
                    *(int *)((char *)game_screen.m_windows[26] + 0x1c) = 0x19;
                    game_screen.set_active_window(0x1a);
                }
            }
        }
    }

    bool full_screen()
    {
        return true;
    }

  private:
    // Out of line (weak) load step machine; defined in another TU.
    bool do_load(int &, int &, rglString &);

    char pad_150[8];       // 0x150
    rglWidget_base *m_158; // 0x158 loading hint text widget
    char pad_160[0x18];    // 0x160
    int m_178;             // 0x178 load step counter
    int m_17c;             // 0x17c load step scratch
    char pad_180[8];       // 0x180
    rglString m_188;       // 0x188
    rglString m_220;       // 0x220
    rglString m_2b8;       // 0x2b8
};

#endif