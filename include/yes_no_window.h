// Reconstructed Yes_no_window: a game window with inline overrides
// for full_screen, deactivate, destructors, and setup_message.

#ifndef WBRE_YES_NO_WINDOW_H
#define WBRE_YES_NO_WINDOW_H

#include "basic_game.h"
#include "game_window.h"
#include "rgl_window_manager.h"

extern char yes_no_ru_flag;

class Yes_no_window : public Game_window
{
  public:
    ~Yes_no_window() {}

    bool full_screen()
    {
        return false;
    }

    void deactivate()
    {
        rgl_window_manager.m_18 = 0;
        basic_game.m_81d1 = 0;
        rgl_window_manager.m_4e99 = 1;
    }

    __attribute__((noinline)) void setup_simple_question(rglString const &a, rglString const &b,
                                                         rglString const &c, int *d)
    {
        str_318.clear();
        m_20 = a;
        if (yes_no_ru_flag)
        {
            basic_game.subprocess_text_for_ru(m_20);
        }
        str_3b0 = b;
        str_448 = c;
        field_1b0 = (long long)d;
        field_1b8 = 0;
        field_1d0 = 0;
        field_308 = 0;
        m_8 = 1;
    }

    void setup_message(rglString const &a, rglString const &b)
    {
        str_318 = a;
        m_20 = b;
        if (yes_no_ru_flag)
        {
            basic_game.subprocess_text_for_ru(str_318);
            basic_game.subprocess_text_for_ru(m_20);
        }
        field_1b0 = 0;
        field_1b8 = 0;
        field_1d0 = 0;
        field_308 = 0;
        m_8 = 0;
    }

  protected:
    char pad_150[0x1b0 - 0x150];
    long long field_1b0;
    long long field_1b8;
    char pad_1c0[0x1d0 - 0x1c0];
    long long field_1d0;
    rglString str_1d8;
    rglString str_270;
    long long field_308;
    char pad_310[8];
    rglString str_318;
    rglString str_3b0;
    rglString str_448;
};

#endif
