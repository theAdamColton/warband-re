#ifndef WBRE_MULTIPLAYER_CLIENT_WINDOW_H
#define WBRE_MULTIPLAYER_CLIENT_WINDOW_H

#include "basic_game.h"
#include "game.h"
#include "game_window.h"
#include "language_manager.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_scrollable_widget.h"
#include "../src/rgl/rgl_snprintf.h"
#include "../src/rgl/rgl_table_cell.h"
#include "../src/rgl/rgl_table_string_cell.h"

extern rglString selected_module_name;        // 0x20fd6e0
extern bool is_selected_module_from_steam;    // 0x20fd598
extern int compatible_multiplayer_version_no; // 0x19dccfc

// Defined in src/game/free_util.cpp / src/game/free_workshop_item.cpp.
bool is_item_from_workshop(rglString name);
rglString get_title_of_workshop_item(rglString title);

class Multiplayer_client_window : public Game_window
{
  public:
    ~Multiplayer_client_window() {}
    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    bool full_screen()
    {
        return true;
    }

    // WBRE_EQUIV _ZN25Multiplayer_client_window12apply_filterEv: target speculatively
    // devirtualizes the six filter-widget get_value_i() calls comparing the vtable[0x90] slot
    // against the binary's 0xdd7ca0; ours compares against the local weak symbol's address (the
    // fuzzer's synthetic slots never match either, so both take the identical fallback virtual
    // call); frame layout, register allocation and EH pads also differ. Filter logic, cell
    // offsets, script call, accumulator order and epilogue call order are identical.
    void apply_filter()
    {
        bool from_workshop = is_item_from_workshop(selected_module_name);
        if (from_workshop)
        {
            selected_module_name = get_title_of_workshop_item(selected_module_name);
            is_selected_module_from_steam = true;
        }

        int hidden_count = 0;
        int hidden_value = 0;
        rglTable_widget *table = m_1b0;
        for (int i = 0; i < (int)table->f_1770.size(); ++i)
        {
            rglTable_row *row = (rglTable_row *)table->f_1770[i];
            rglTable_cell *cell;
            if (m_320->get_value_i() != 0)
            {
                if (m_330->get_value_i() != 0)
                {
                    cell = (rglTable_cell *)row->m_children[11];
                    if (cell->value_i == 0)
                        goto hide;
                }
                if (m_340->get_value_i() != 0)
                {
                    cell = (rglTable_cell *)row->m_children[2];
                    if (cell->value_i != compatible_multiplayer_version_no)
                        goto hide;
                    rglTable_string_cell *name_cell = (rglTable_string_cell *)row->m_children[8];
                    rglString cell_name(name_cell->m_text);
                    if (!cell_name.same_as(selected_module_name))
                        goto hide;
                }
                if (m_338->get_value_i() != 0)
                {
                    cell = (rglTable_cell *)row->m_children[14];
                    if (cell->value_bool != 0)
                        goto hide;
                }
                int region = m_360->get_value_i();
                if (region > 0)
                {
                    cur_game->run_game_script(0x2e, region - 1, 0);
                    cell = (rglTable_cell *)row->m_children[4];
                    if (cell->value_i != basic_game.registers[0])
                        goto hide;
                }
                int limit_widget = m_358->get_value_i();
                if (limit_widget > 0)
                {
                    int limit = 0x96;
                    if (limit_widget == 1)
                        limit = 0x4b;
                    else if (limit_widget == 2)
                        limit = 0x64;
                    else if (limit_widget == 3)
                        limit = 0xc8;
                    cell = (rglTable_cell *)row->m_children[12];
                    if (cell->value_i > limit)
                        goto hide;
                }
            }
            row->f_3d1 = true;
            continue;
        hide:
            row->f_3d1 = false;
            ++hidden_count;
            hidden_value += ((rglTable_cell *)row->m_children[11])->value_i;
        }

        char buf[0x400];
        rgl_snprintf(buf, 0x400, language_manager.get_text(rglString("ui_filter_info")).char_p(),
                     hidden_count, hidden_value);
        m_318->set_text(rglString(buf));
    }

  private:
    char pad_150[0x60];     // 0x150
    rglTable_widget *m_1b0; // 0x1b0: server list table
    char pad_1b8[8];        // 0x1b8
    rglString m_1c0;        // 0x1c0
    char pad_258[0x10];     // 0x258
    rglString m_268;        // 0x268
    char pad_300[0x18];     // 0x300
    rglWidget_base *m_318;  // 0x318: filter info text (set_text)
    rglWidget_base *m_320;  // 0x320: filter widget
    char pad_328[8];        // 0x328
    rglWidget_base *m_330;  // 0x330: filter widget
    rglWidget_base *m_338;  // 0x338: filter widget
    rglWidget_base *m_340;  // 0x340: filter widget
    char pad_348[0x10];     // 0x348
    rglWidget_base *m_358;  // 0x358: filter widget
    rglWidget_base *m_360;  // 0x360: filter widget
    char pad_368[0x10];     // 0x368
    rglString m_378;        // 0x378
    char pad_410[8];        // 0x410
    rglString m_418;        // 0x418
};

#endif