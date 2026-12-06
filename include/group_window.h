#ifndef WBRE_GROUP_WINDOW_H
#define WBRE_GROUP_WINDOW_H

#include "game_window.h"
#include "game.h"
#include "language_manager.h"
#include "rgl_window_manager.h"
#include "widget_create.h"
#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_popup.h"
#include "../src/rgl/rgl_resource_manager.h"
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

    // WBRE_WIP _ZN12Group_window8activateEv: same calls/stores/branches; GCC lays the [demoted seed=0x9fbeb7a13d2e2a1a: run #12 (eq1): call #23 differs: target=_ZNSt6vectorIP8rglPopupSaIS1_EE19_M_emplace_back_auxIIRKS1_EEEvDpOT_((34275808, ] [demoted seed=0x1318125da7bd0d75: run #24 (eq1): call #23 differs: target=_ZNSt6vectorIP8rglPopupSaIS1_EE19_M_emplace_back_auxIIRKS1_EEEvDpOT_((34275808, ]
    // frame out 0x10 bytes larger with the set_size vector at rsp+0x20 (ours rsp+0x10)
    // and therefore shifts every temp slot/register allocation, nothing semantic.
    void activate()
    {
        m_150 = new rglPopup(rglString("group"));
        rglVec2 pos{0.3f, 0.25f};
        rglVec2 size{0.375f, 0.33f};
        m_150->local_position = pos;
        if (m_150->parent)
            m_150->parent->update_child(m_150);
        else
            m_150->position = m_150->local_position;
        // Slot casts keep these calls plain indirect virtual calls (the original
        // did not see the derived overrides from this TU).
        typedef void (*void_fn)(rglWidget_base *);
        typedef void (*vec_fn)(rglWidget_base *, const rglVec2 &);
        typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
        typedef void (*set_text_fn)(rglWidget_base *, const rglString &);
        typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
        void **v150 = *(void ***)m_150;
        ((void_fn)v150[0xe8 / sizeof(void *)])(m_150);
        ((vec_fn)v150[0xf0 / sizeof(void *)])(m_150, size);
        rglMesh *mesh = rgl_rm.get_mesh(rglString("message_window"))->create_copy();
        ((set_mesh_fn)v150[0x120 / sizeof(void *)])(m_150, RGL_WIDGET_MESH_0, mesh);

        m_160 = new rglWidget_base();
        m_160->set_position(rglVec2{0.05f, 0.29f});
        void **v160 = *(void ***)m_160;
        ((vec_fn)v160[0xf0 / sizeof(void *)])(m_160, rglVec2{0.4f, 0.1f});
        ((set_text_fn)v160[0x198 / sizeof(void *)])(m_160, m_20);
        ((add_child_fn)v150[0x1e8 / sizeof(void *)])(m_150, m_160);

        for (int i = 0; i < 6; i++)
            m_168[i] = 0;
        for (int i = 0; i < m_1c8; i++)
            m_168[i] = create_longer_button(m_150, m_308[i], 0.05f, 0.3f - (6 - m_1c8 + i) * 0.05f, 0.04f);

        rgl_window_manager.m_4e98 = true;
        rgl_window_manager.m_popups.push_back(m_150);
        m_268 = rgl_window_manager.m_mouse_visible;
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
    rglPopup *m_150; // 0x150
    char pad_158[0x160 - 0x158];
    rglWidget_base *m_160;      // 0x160
    rglWidget_base *m_168[6];   // 0x168 group buttons
    rglContainer_widget *m_198; // 0x198 list box
    rglWidget_base *m_1a0;      // 0x1a0 party group information label
    rglWidget_base *m_1a8;      // 0x1a8 rename button
    rglWidget_base *m_1b0;      // 0x1b0 close button
    int m_1b8;                  // 0x1b8 previous listbox value
    int m_1bc;                  // 0x1bc selected party
    int m_1c0;                  // 0x1c0 selected party group
    int m_1c4;                  // 0x1c4 chosen party group
    int m_1c8;                  // 0x1c8 number of group buttons
    rglString m_1d0;
    bool m_268; // 0x268
    char pad_269[0x270 - 0x269];
    rglString m_270;
    rglString m_308[6];
};

#endif
