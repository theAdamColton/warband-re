// Reconstructed Inventory_window: a game window that takes the full screen
// and clears all windows on deactivate.

#ifndef WBRE_INVENTORY_WINDOW_H
#define WBRE_INVENTORY_WINDOW_H

#include "../src/rgl/rgl_snprintf.h"
#include "../src/rgl/rgl_widget.h"
#include "game.h"
#include "item.h"
#include "game_window.h"
#include "language_manager.h"
#include "rgl_window_manager.h"

class rglImage_button_widget;
class rglInventory_slot_widget;

class Inventory_window : public Game_window
{
  public:
    virtual ~Inventory_window() {}

    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    // Creates (or refreshes) the character image: a shadow widget plus the image
    // button itself, configured from the module ini, attached to the inventory
    // container, and carrying the character tableau mesh (record game_tableaus[1]).
    // Not reconstructed: the body calls the original TU's local ini-setup helper
    // (0xebb570, an out-of-scope local symbol the EQUIV fuzzer cannot resolve),
    // and the residual delta is codegen-only (register allocation / cold-block
    // layout), so it can be neither MATCHed nor EQUIV'd here. Declared only so
    // the class interface matches the target.
    void create_character_image(rglImage_button_widget *&image, rglWidget_base *&widget,
                                rglString const &button_name, rglString const &shadow_name, int a, int b);

    // Checks whether the item was bought/sold against the troop's inventory or
    // equipment slot flags and, if so, posts the matching reclaim message;
    // returns whether it did (check_slot tests it).
    // WBRE_EQUIV _ZN16Inventory_window23check_reclaim_violationER4Itemii: identical guards, item-kind test, troop/count selection (inv_count inlined to the same table), both slot loops and the posted message; only codegen differs: the target peels the inv loops with the increment duplicated for the && and keeps one shared epilogue block, while our GCC duplicates the early-return epilogue, rotates the loops the other way and lays the cold blocks out differently (817 vs 842 bytes).
    bool check_reclaim_violation(Item &item, int row, int slot)
    {
        int id = item.item_id;
        if (id == -1)
            return false;
        int flag = row < 2 ? m_7c0[row][slot] : m_e70[row - 2][slot];
        if (flag & 1)
            return false;
        if ((item_kinds[id].properties & 0xff) != 0xb)
            return false;
        bool found = false;
        if (row == 1)
        {
            int t = m_18;
            int count;
            if (t == cur_game->field_750 && m_8 == 0)
                count = 9;
            else
                count = cur_game->troop_kinds[t].inv_count();
            for (int i = 0; i < count; i++)
                if (cur_game->troop_kinds[t].inv[i].item_id == id && (m_7c0[1][i] & 1))
                    found = true;
            if (found)
            {
                rglString msg("ui_reclaim_your_sold_goods");
                rgl_window_manager.post_message_line(language_manager.get_text(msg), -1, false);
            }
        }
        else
        {
            int t = cur_game->player_troop;
            int count;
            if (t == cur_game->field_750 && m_8 == 0)
                count = 9;
            else
                count = cur_game->troop_kinds[t].inv_count();
            for (int i = 0; i < count; i++)
                if (cur_game->troop_kinds[t].inv[i].item_id == id && (m_7c0[0][i] & 1))
                    found = true;
            for (int i = 0; i < 10; i++)
                if (cur_game->troop_kinds[t].f_1008[i].item_id == id && (m_e70[0][i] & 1))
                    found = true;
            if (found)
            {
                rglString msg("ui_return_your_bought_goods");
                rgl_window_manager.post_message_line(language_manager.get_text(msg), -1, false);
            }
        }
        return found;
    }

    static void get_item_type_string(char *buf, int item_id)
    {
        Item_kind &kind = item_kinds[item_id];
        buf[0] = 0;
        unsigned long long properties = kind.properties;
        int type = properties & 0xff;
        if (type == 4)
        {
            if (properties & 0x200000)
                rgl_snprintf(buf, 0x200,
                             language_manager.get_text(rglString("ui_polearm_no_shield")).char_p());
            else
                rgl_snprintf(buf, 0x200, language_manager.get_text(rglString("ui_polearm")).char_p());
        }
        else if (type == 3)
        {
            if (properties & 0x200000)
                rgl_snprintf(buf, 0x200, language_manager.get_text(rglString("ui_two_handed")).char_p());
            else
                rgl_snprintf(buf, 0x200,
                             language_manager.get_text(rglString("ui_two_handed_one_handed")).char_p());
        }
        else
        {
            rgl_snprintf(buf, 0x200, language_manager.get_text(rglString("ui_one_handed")).char_p());
        }
    }

    // Refresh every inventory and equipment slot for the troops on display.
    // WBRE_EQUIV _ZN16Inventory_window13refresh_menusEv: identical logic; GCC keeps the
    // inlined inv_count result in eax instead of r15d and spills it before the zero test.
    void refresh_menus()
    {
        for (int page = 0; page < m_dc0; page++)
        {
            int t = cur_game->player_troop;
            if (page != 0)
                t = m_18;
            int count;
            if (t == cur_game->field_750 && m_8 == 0)
                count = 9;
            else
                count = cur_game->troop_kinds[t].inv_count();
            for (int i = 0; i < count; i++)
                refresh_slot(m_1c0[page][i], cur_game->troop_kinds[t].inv[i], i, m_7c0[page], page, false);
        }
        for (int row = 0; row < m_dc4; row++)
        {
            int t = cur_game->player_troop;
            if (row != 0)
                t = m_18;
            for (int i = 0; i < 10; i++)
            {
                if (m_dd0[row][i])
                    refresh_slot(m_dd0[row][i], cur_game->troop_kinds[t].f_1008[i], i, m_e70[row], row, true);
            }
        }
        update_armor_info(&m_f18, cur_game->player_troop);
        if (m_dc4 == 2)
            update_armor_info(&m_f38, m_18);
    }

    // Refresh a money label: which == 0 shows the player's gold, otherwise the
    // gold of the currently selected troop (m_18).
    void update_gold(int which)
    {
        Game *game = cur_game;
        int troop_no = game->player_troop;
        if (which)
            troop_no = m_18;
        char buf[512];
        rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_money_value")).char_p(),
                     game->get_money_string(game->troop_kinds[troop_no].gold).char_p());
        m_180[which]->set_text(rglString(buf));
    }

    // WBRE_EQUIV _ZN16Inventory_window13exchange_goldEi: identical logic; GCC
    // assigns the two stack temporaries to r12/r13 the other way round, which
    // also reorders the exception-landing-pad jumps.
    void exchange_gold(int amount)
    {
        m_f78 += amount;
        char buf[512];
        if (m_f78 < 0)
        {
            rgl_snprintf(buf, sizeof buf,
                         language_manager.get_text(rglString("ui_notification_payment_value")).char_p(),
                         cur_game->get_money_string(-m_f78).char_p());
        }
        else if (m_f78 == 0)
        {
            rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_no_cost")).char_p());
        }
        else
        {
            rgl_snprintf(
                buf, sizeof buf,
                language_manager.get_text(rglString("ui_notification_payment_receive_value")).char_p(),
                cur_game->get_money_string(m_f78).char_p());
        }
        m_f10->set_text(rglString(buf));
    }

  private:
    void refresh_slot(rglInventory_slot_widget *slot, Item &item, int index, int *states, int group,
                      bool equipment);

    // Refresh the four armour/encumbrance labels (widgets[0..3]) for the eight
    // equipment slots of troop troop_no: head/body/leg armour sums plus the
    // encumbrance total (ammo-consumed weight scaled by the remaining fraction).
    // WBRE_WIP _ZN16Inventory_window17update_armor_infoEPP14rglWidget_basei: identical guards, head/leg armor-kind switches and clamps, body_armor/max_ammo calls, encumbrance scaling and the four label updates; only codegen differs: GCC if-converts the clamps (cmovns), rotates the loop, inlines max_ammo (target calls it out of line) and lays out the switch tables/landing pads differently (1490 vs 1508 bytes) [demoted seed=0x577af4cfe937b853: run #39 (float): stop mismatch: target=fault:0xcec vs ours=fault:0xcb0]
    void update_armor_info(rglWidget_base **widgets, int troop_no)
    {
        int head = 0;
        int body = 0;
        int legs = 0;
        float encumbrance = 0.0f;
        Item *equip = cur_game->troop_kinds[troop_no].f_1008;
        for (int i = 0; i < 8; i++)
        {
            Item &item = equip[i];
            if (item.item_id >= 0)
            {
                if (i > 3)
                {
                    head += item.head_armor();
                    body += item.body_armor();
                    legs += item.leg_armor();
                }
                float weight = item_kinds[item.item_id].weight;
                unsigned type = item_kinds[item.item_id].properties & 0xff;
                if (((type - 10) & 0xfffffff7) == 0 || type - 5 < 2)
                {
                    int mx = item.max_ammo();
                    weight *= (float)(mx - (unsigned char)item.b0) / (float)mx;
                }
                else if (type == 7 && (short)item.cur_ammo == 0)
                {
                    weight = 0.0f;
                }
                encumbrance += weight;
            }
        }
        for (int i = 0; i < 4; i++)
            widgets[i]->f_223 = true;
        char buf[0x200];
        rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_head_armor")).char_p(), head);
        widgets[0]->set_text(rglString(buf));
        rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_body_armor")).char_p(), body);
        widgets[1]->set_text(rglString(buf));
        rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_leg_armor")).char_p(), legs);
        widgets[2]->set_text(rglString(buf));
        rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_encumbrance")).char_p(),
                     encumbrance);
        widgets[3]->set_text(rglString(buf));
    }

    char pad_150[0x180 - 0x150];
    rglWidget_base *m_180[2]; // 0x180 money labels
    char pad_190[0x1c0 - 0x190];
    rglInventory_slot_widget *m_1c0[2][96]; // 0x1c0 inventory slot widgets
    int m_7c0[2][96];                       // 0x7c0 inventory slot states
    char pad_ac0[0xdc0 - 0xac0];
    int m_dc0; // 0xdc0 number of inventory rows shown
    int m_dc4; // 0xdc4 number of equipment rows shown
    char pad_dc8[0xdd0 - 0xdc8];
    rglInventory_slot_widget *m_dd0[2][10]; // 0xdd0 equipment slot widgets
    int m_e70[4][10];                       // 0xe70 equipment slot states
    rglWidget_base *m_f10;                  // 0xf10
    rglWidget_base *m_f18;                  // 0xf18
    char pad_f20[0xf38 - 0xf20];
    rglWidget_base *m_f38; // 0xf38
    char pad_f40[0xf78 - 0xf40];
    int m_f78; // 0xf78
};

#endif
