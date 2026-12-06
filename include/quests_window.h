// Reconstructed Quests_window: the quest log window. Inherits Game_window.

#ifndef WBRE_QUESTS_WINDOW_H
#define WBRE_QUESTS_WINDOW_H

#include "game.h"
#include "game_screen.h"
#include "game_window.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_keys.h"
#include "../src/rgl/rgl_scrollable_widget.h"
#include "../src/rgl/rgl_widget.h"

class Quests_window : public Game_window
{
  public:
    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    // WBRE_EQUIV _ZN13Quests_window5checkEf: same logic; GCC keeps the three virtual calls
    // (get_event/set_value_i/add_event) as direct tail calls where the target speculatively
    // devirtualises and inlines the tiny base bodies behind a vtable-slot guard.
    void check(float dt)
    {
        (void)dt;
        if (rgl_window_manager.m_mouse_wheel != 0)
        {
            m_170->f_818[1]->scroll_up_down((float)rgl_window_manager.m_mouse_wheel);
            m_170->f_818[1]->add_event((rglWindow_event)0x10000);
        }

        for (int i = 0; i < m_390; i++)
        {
            if (m_398[i]->get_event((rglWindow_event)0x10000))
            {
                m_394 = i;
                update_quest_description();
            }
        }

        if (m_160->get_event((rglWindow_event)0x10000))
        {
            if (m_8 == 0)
            {
                m_160->set_value_i(1);
                return;
            }
            m_8 = 0;
            game_screen.set_active_window(9);
            return;
        }

        if (m_168->get_event((rglWindow_event)0x10000))
        {
            if (m_8 == 1)
            {
                m_168->set_value_i(1);
                return;
            }
            m_8 = 1;
            game_screen.set_active_window(9);
            return;
        }

        if (m_158->get_event((rglWindow_event)0x10000))
            game_screen.set_active_window(m_1c);
        else if (rgl_keys.down[1] == 0 && rgl_keys.was_down[1] != 0)
            game_screen.set_active_window(m_1c);
    }

    ~Quests_window() {}

    void update_quest_description()
    {
        // Slot casts: the original made plain indirect vtable calls for these
        // (the inline bodies in rgl_widget.h must not be inlined here).
        typedef void (*add_extra_text_fn)(rglWidget_base *, rglString const &, rglVec2 const &);
        typedef void (*hide_fn)(rglWidget_base *);
        // The selected quest, re-derived at every use like the original's record macro.
#define QREC (&cur_game->quests[m_quest_indices[m_394]])
        m_180->set_text(QREC->m_1c8);
        ((add_extra_text_fn *)(*(void ***)m_180))[0x1b0 / sizeof(void *)](m_180, QREC->m_260,
                                                                          rglVec2{-0.0f, 0.43125f});
        Game *game = cur_game;
        int start_time = (int)game->quests[m_quest_indices[m_394]].m_d78;
        basic_game.m_810 = "";
        game->run_game_script(0x13, start_time / 24, start_time);
        char buf[512];
        rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_given_on_date")).char_p(),
                     rglString(basic_game.m_810).char_p());
        ((add_extra_text_fn *)(*(void ***)m_180))[0x1b0 / sizeof(void *)](m_180, rglString(buf),
                                                                          rglVec2{0.0f, 0.38125f});
        int days = (int)((float)(long)rgl_cur_msec[1] / 100000.0f / 24.0f) - (int)(QREC->m_d78 / 24.0f);
        rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_days_since_given")).char_p(),
                     days);
        ((add_extra_text_fn *)(*(void ***)m_180))[0x1b0 / sizeof(void *)](m_180, rglString(buf),
                                                                          rglVec2{0.0f, 0.35f});
        ((add_extra_text_fn *)(*(void ***)m_180))[0x1b0 / sizeof(void *)](m_180, rglString(QREC->m_130),
                                                                          rglVec2{0.0f, 0.31875f});
        if (QREC->m_2f8 & 1)
        {
            rgl_snprintf(buf, sizeof buf,
                         language_manager.get_text(rglString("ui_quest_progression_number")).char_p(),
                         (unsigned char)QREC->m_398);
            m_188->set_text(rglString(buf));
            m_188->unhide();
        }
        else
            ((hide_fn *)(*(void ***)m_188))[0x1b8 / sizeof(void *)](m_188);
#undef QREC
    }

  private:
    char pad_150[8];             // 0x150
    rglWidget_base *m_158;       // 0x158 cancel button
    rglWidget_base *m_160;       // 0x160 active quests button
    rglWidget_base *m_168;       // 0x168 finished quests button
    rglScrollable_widget *m_170; // 0x170 quest list scroll area
    char pad_178[8];             // 0x178
    rglWidget_base *m_180;       // 0x180 quest description text
    rglWidget_base *m_188;       // 0x188 quest progression number
    int m_quest_indices[0x80];   // 0x190
    int m_390;                   // 0x390 quest count
    int m_394;                   // 0x394 selected quest
    rglWidget_base *m_398[0x80]; // 0x398 quest entry widgets
};

#endif