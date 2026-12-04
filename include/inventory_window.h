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

    // Refresh a money label: which == 0 shows the player's gold, otherwise the
    // gold of the currently selected troop (m_18).
    // WBRE_WIP _ZN16Inventory_window11update_goldEi: target hoists the cur_game load and player_troop read before the branch; ours sinks them into the zero arm and reloads cur_game at the call (same semantics) [demoted seed=0x9e42bd446a91e98: run #9 (float): stop mismatch: target=fault:0x74c vs ours=ret]
    void update_gold(int which)
    {
        int troop_no = which ? m_18 : cur_game->player_troop;
        char buf[512];
        rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_money_value")).char_p(),
                     cur_game->get_money_string(cur_game->troop_kinds[troop_no].gold).char_p());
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
    char pad_150[0x180 - 0x150];
    rglWidget_base *m_180[2]; // 0x180 money labels
    char pad_190[0xf10 - 0x190];
    rglWidget_base *m_f10; // 0xf10
    char pad_f18[0xf78 - 0xf18];
    int m_f78; // 0xf78
};

#endif
