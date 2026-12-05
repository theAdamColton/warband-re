// Reconstructed Yes_no_window: a game window with inline overrides
// for full_screen, deactivate, destructors, and setup_message.

#ifndef WBRE_YES_NO_WINDOW_H
#define WBRE_YES_NO_WINDOW_H

#include "basic_game.h"
#include "game_screen.h"
#include "game_window.h"
#include "rgl_window_manager.h"

#include "../src/rgl/rgl_keys.h"
#include "../src/rgl/rgl_widget.h"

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
        field_1b0 = d;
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

    // WBRE_EQUIV _ZN13Yes_no_window5checkEf: only basic-block layout/branch polarity differs (target keeps
    // the B-widget path inline and sinks the shared yes block; GCC sinks the yes block itself), same calls,
    // field updates and close/destruct sequence.
    virtual void check(float dt)
    {
        (void)dt;
        rgl_window_manager.m_mouse_visible = true;
        if (m_180 != 0 && m_180->get_event((rglWindow_event)0x10000))
            goto yes;
        if (m_188 != 0)
        {
            if (!m_188->get_event((rglWindow_event)0x10000) && !rgl_keys.clicked(1))
                return;
            if (field_1b0)
                *field_1b0 = 1;
            goto close;
        }
        if (!rgl_keys.clicked(0x1c))
            return;
    yes:
        if (field_1b0)
            *field_1b0 = 0;
        if (field_1b8 && m_168)
            *field_1b8 = *(rglString *)((char *)m_168 + 0x230);
        if (field_1d0 && m_178)
            *field_1d0 = m_178->get_value_i();
        if (field_1c0 && m_190)
            *field_1c0 = *(rglString *)((char *)m_190 + 0x230);
        if (field_1c8 && m_198)
            *field_1c8 = *(rglString *)((char *)m_198 + 0x230);
    close:
        if (field_308)
        {
            rglString *end = (rglString *)field_308 + ((size_t *)field_308)[-1];
            while ((char *)end != (char *)field_308)
                (--end)->~rglString();
            operator delete[]((char *)field_308 - 8);
            field_308 = 0;
        }
        m_180 = 0;
        game_screen.pop_active_window();
    }

  protected:
    char pad_150[0x168 - 0x150];
    rglWidget_base *m_168; // 0x168
    char pad_170[0x178 - 0x170];
    rglWidget_base *m_178; // 0x178
    rglWidget_base *m_180; // 0x180
    rglWidget_base *m_188; // 0x188
    rglWidget_base *m_190; // 0x190
    rglWidget_base *m_198; // 0x198
    char pad_1a0[0x1b0 - 0x1a0];
    int *field_1b0;
    rglString *field_1b8;
    rglString *field_1c0;
    rglString *field_1c8;
    int *field_1d0;
    rglString str_1d8;
    rglString str_270;
    long long field_308;
    char pad_310[8];
    rglString str_318;
    rglString str_3b0;
    rglString str_448;
};

#endif
