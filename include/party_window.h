// Reconstructed Party_window: a game window with inline overrides
// for full_screen/reactivate and a pointer member freed in the destructor.

#ifndef WBRE_PARTY_WINDOW_H
#define WBRE_PARTY_WINDOW_H

#include "game_window.h"
#include "mission.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_ini_file.h"
#include "../src/rgl/rgl_scrollable_widget.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_vec.h"

class Party;

extern void *cur_presentation_container;
extern rglIni_file game_variables_ini;

class Party_window : public Game_window
{
  public:
    ~Party_window()
    {
        if (m_158)
            delete m_158;
    }

    void deactivate()
    {
        for (size_t i = 0; i < (size_t)(m_160 - m_158); i++)
        {
            void *e = m_158[i];
            cur_presentation_container = 0;
            *(void **)((char *)e + 8) = *(void **)e;
            e = m_158[i];
            if (e)
            {
                void *inner = *(void **)e;
                *(void **)((char *)e + 8) = inner;
                if (inner)
                    ::operator delete(inner);
                ::operator delete(e);
            }
        }
        m_160 = m_158;
        cur_presentation_container = 0;
        rgl_window_manager.clear_all();
        Mission::use_true_random_faces = 0;
    }

    bool full_screen()
    {
        return true;
    }

    void reactivate()
    {
        update_info_board();
        Mission::use_true_random_faces = 1;
    }

    void update_info_board();

    // Lays out one page of party-member rows: the member buttons stack from
    // the bottom of the (clamped) list height, the page header and the
    // scrollable member list are resized to match.
    // WBRE_EQUIV _ZN12Party_window30update_member_button_positionsEiiPK5Partyi: identical statements,
    // calls, branches and frame; only SSE register allocation differs (the target keeps the clamped
    // height in xmm1 and `total` in xmm6, ours needs an extra `movaps` to move the min out of xmm0
    // before reusing it for layout_size.x, and re-loads `total` in the final subtraction).
    void update_member_button_positions(int page, int type, Party const *party, int count)
    {
        float unit;
        {
            rglString key("party_b_member_h");
            unit = game_variables_ini.get_float_value_with_key(key);
        }
        float total = (float)count * unit;
        if (total < bar_amount[type])
            total = total + unit * 0.2f < bar_amount[type] ? total + unit * 0.2f : bar_amount[type];

        for (int i = 0; i < count; i++)
        {
            rglWidget_base *button = buttons[page][type][i];
            rglVec2 pos;
            pos.x = button->local_position.x;
            pos.y = total - (float)(i + 1) * unit;
            button->set_position(pos);
        }

        members_page[page][type]->set_size(rglVec2{members_page[page][type]->layout_size.x, total});

        float x = bar_amount[type] < total ? bar_amount[type] : total;
        member_list[page][type]->set_size(rglVec2{member_list[page][type]->layout_size.x, x});
        rglScrollable_widget *list = member_list[page][type];
        list->local_position.y = bar_start[type] + bar_amount[type] - x;
        rglWidget_base *parent = list->parent;
        if (parent != 0)
            parent->update_child(list);
        else
            list->position = list->local_position;
        list->update_children();
        member_list[page][type]->update_sliders();
    }

  private:
    char pad_150[0x8]; // 0x150
    void **m_158;      // 0x158
    void **m_160;      // 0x160
    char pad_168[0x260 - 0x168];
    rglScrollable_widget *member_list[2][2]; // 0x260
    rglWidget_base *members_page[2][2];      // 0x280
    rglWidget_base *buttons[2][2][512];      // 0x2a0
    float bar_amount[2];                     // 0x42a0
    float bar_start[2];                      // 0x42a8
};

#endif
