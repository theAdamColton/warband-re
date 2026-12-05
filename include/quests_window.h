// Reconstructed Quests_window: the quest log window. Inherits Game_window.

#ifndef WBRE_QUESTS_WINDOW_H
#define WBRE_QUESTS_WINDOW_H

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

    void update_quest_description();

  private:
    char pad_150[8];             // 0x150
    rglWidget_base *m_158;       // 0x158 cancel button
    rglWidget_base *m_160;       // 0x160 active quests button
    rglWidget_base *m_168;       // 0x168 finished quests button
    rglScrollable_widget *m_170; // 0x170 quest list scroll area
    char pad_178[0x190 - 0x178]; // 0x178
    int m_quest_indices[0x80];   // 0x190
    int m_390;                   // 0x390 quest count
    int m_394;                   // 0x394 selected quest
    rglWidget_base *m_398[0x80]; // 0x398 quest entry widgets
};

#endif