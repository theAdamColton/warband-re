#ifndef WBRE_GROUP_WINDOW_H
#define WBRE_GROUP_WINDOW_H

#include "game_window.h"
#include "game.h"
#include "language_manager.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_snprintf.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_widget.h"

class Group_window : public Game_window
{
  public:
    ~Group_window() {}

    bool full_screen()
    {
        return false;
    }

    void deactivate()
    {
        rgl_window_manager.m_4e99 = true;
    }

    // WBRE_EQUIV _ZN12Group_window10reactivateEv: target carries a -fstack-protector canary
    // (frame) that ours lacks; the 9 set_text calls and the char_p/operator= tail are identical
    void reactivate()
    {
        m_198->m_children[0]->set_text(cur_game->party_groups[8]);
        m_198->m_children[1]->set_text(cur_game->party_groups[7]);
        m_198->m_children[2]->set_text(cur_game->party_groups[6]);
        m_198->m_children[3]->set_text(cur_game->party_groups[5]);
        m_198->m_children[4]->set_text(cur_game->party_groups[4]);
        m_198->m_children[5]->set_text(cur_game->party_groups[3]);
        m_198->m_children[6]->set_text(cur_game->party_groups[2]);
        m_198->m_children[7]->set_text(cur_game->party_groups[1]);
        m_198->m_children[8]->set_text(cur_game->party_groups[0]);
        m_1d0 = cur_game->party_groups[m_1c0].char_p();
    }

    // WBRE_EQUIV _ZN12Group_window36update_party_group_information_labelEv: target picks the fallback/name pointer with cmovne before char_p and keeps this in rbp; GCC 5.4 emits the equivalent cmove on rdi after the get_data_text null test
    void update_party_group_information_label()
    {
        char text[512];
        char group_info[512];
        char troop_info[512];
        int group = *(int *)((char *)m_198 + 0x2f8);
        rgl_snprintf(group_info, sizeof group_info, cur_game->party_groups[8 - group].char_p());

        Troop_kind *troop = &cur_game->troop_kinds[m_1bc];
        const rglString *troop_name = (const rglString *)((char *)troop + 8);
        if (*(char *)troop == '\0')
        {
            const rglString *data_name =
                language_manager.get_data_text(*(const rglString *)((char *)troop + 0x1d0));
            if (data_name)
                troop_name = data_name;
        }
        rgl_snprintf(troop_info, sizeof troop_info, troop_name->char_p());

        rgl_snprintf(text, sizeof text,
                     language_manager.get_text(rglString("ui_party_b_group_information")).char_p(),
                     troop_info, group_info);
        m_1a0->set_text(rglString(text));
    }

  protected:
    char pad_150[0x198 - 0x150];
    rglContainer_widget *m_198; // 0x198 list box
    rglWidget_base *m_1a0;      // 0x1a0 party group information label
    char pad_1a8[0x1bc - 0x1a8];
    int m_1bc; // 0x1bc selected party
    int m_1c0; // 0x1c0 selected party group
    char pad_1c4[0x1d0 - 0x1c4];
    rglString m_1d0;
    char pad_268[0x270 - 0x268];
    rglString m_270;
    rglString m_308[6];
};

#endif
