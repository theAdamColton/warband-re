// Menu_window: the main menu window. Inherits Game_window; adds a
// window pointer at 0x150 (the rglWindow created in activate) and an
// additional virtual setup_menu().

#ifndef WBRE_MENU_WINDOW_H
#define WBRE_MENU_WINDOW_H

#include <cmath>

#include "basic_game.h"
#include "game.h"
#include "game_window.h"
#include "language_manager.h"
#include "rgl_window_manager.h"
#include "script.h"
#include "../src/rgl/rgl_ini_file.h"
#include "../src/rgl/rgl_scrollable_widget.h"
#include "../src/rgl/rgl_widget.h"

extern void *cur_presentation_container;
extern rglIni_file game_variables_ini;

// One menu option of the game_menus table: the string id shown on it and the
// script condition that decides whether it is offered. 0x318 bytes.
struct Game_menu_item
{
    char pad_0[0x130];
    rglString text_id;       // 0x130
    Statement_block trigger; // 0x1c8
    char pad_270[0x318 - 0x270];
};

// One game_menus entry (0x288 bytes), indexed by cur_game->field_14464.
struct Game_menu
{
    rglString fallback;  // 0x00 used when the title id has no translation
    rglString title;     // 0x98
    unsigned char flags; // 0x130 (bit 0x10: leave the widgets hidden state alone)
    char pad_131[0x278 - 0x131];
    int num_items;         // 0x278
    Game_menu_item *items; // 0x280
};

extern Game_menu *game_menus;

// rglWidget_base keeps text_position/text_size protected; setup_menu writes them
// through this view of the same object.
struct Widget_text_view : rglWidget_base
{
    rglVec2 &text_pos()
    {
        return text_position;
    }
    rglVec2 &text_sz()
    {
        return text_size;
    }
};

class Menu_window : public Game_window
{
  public:
    ~Menu_window()
    {
        void *old = presentation;
        cur_presentation_container = 0;
        presentation_backup = old;
        if (old != 0)
            delete old;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
        m_150 = nullptr;
    }

    void reset() {}

    bool full_screen()
    {
        return true;
    }

    // Fills the menu from the game_menus entry of the current game mode: the
    // header text, then one widget per offered option, then the item layout.
    // WBRE_EQUIV _ZN11Menu_window10setup_menuEv: identical statements, calls, field offsets, constants
    // and branch structure (the ini width read with its zero default, the title lookup/assign/
    // remove_capped_parts chain, the header fit with its sqrtf length test, the sixteen
    // hide/undisable widgets, the item loop with its run(8) condition, text/tooltip/disable writes and
    // the 0.04-float item spacing); only codegen differs -- the target checks every virtual slot
    // against the known implementation (hide/undisable/unhide/disable/set_tooltip_text) and inlines
    // the matching body, it multiplies the game_menus index by 648 with a lea chain where we use
    // imul, and it rotates the two loops and lays out a 0x168-byte frame where ours needs 0x2b8
    // (register allocation / block layout only).
    virtual void setup_menu()
    {
        float width = game_variables_ini.get_float_value_with_key("game_menu_width");
        if (width == 0.0f)
            width = 0.65f;

        Game_menu &menu = game_menus[cur_game->field_14464];
        const rglString *title = language_manager.get_data_text(menu.title);
        {
            rglString text = basic_game.process_text(title ? *title : menu.fallback, false);
            cur_game->field_780 = text;
        }
        {
            rglString header_text = cur_game->field_780.remove_capped_parts();
            rglScrollable_widget *header_list = (rglScrollable_widget *)m_270;
            rglWidget_base *header = header_list->f_830->m_children[0];
            header->set_text(header_text);
            rglVec2 corner = header_list->f_840;
            float length = sqrtf(corner.x * corner.x + corner.y * corner.y);
            if (length > 0.0f)
            {
                header->set_size(corner);
                rglVec2 fit = header->update_text();
                header->set_size(fit);
                ((Widget_text_view *)header)->text_pos().y =
                    fit.y - ((Widget_text_view *)header_list)->text_sz().y * 0.63f - 0.001f;
                header->update_text();
            }
            header_list->do_updates_for_size_change();
        }

        for (int i = 0; i < 16; i++)
        {
            m_1a0[i]->hide();
            m_1a0[i]->undisable();
        }

        for (int i = 0; i < menu.num_items && m_220 <= 15; i++)
        {
            cur_game->pad_164e0[0] = 0;
            basic_game.m_7eb8.clear();
            if (menu.items[i].trigger.run(8))
            {
                const rglString *id = language_manager.get_data_text(menu.items[i].text_id);
                rglString text = basic_game.process_text(id ? *id : menu.items[i].text_id, false);
                rglString cleaned = text.remove_capped_parts();
                rglWidget_base *widget = m_1a0[m_220];
                widget->set_text(cleaned);
                if (!(menu.flags & 0x10))
                    widget->unhide();
                if (cur_game->pad_164e0[0])
                    widget->disable();
                else if (basic_game.m_7eb8.get_length() != 0)
                    widget->set_tooltip_text(basic_game.m_7eb8);
                m_224[m_220] = i;
                m_220 = m_220 + 1;
            }
        }

        float spacing = (float)m_220 * 0.04f;
        float top = spacing > 0.24f ? spacing : 0.24f;
        float half = width * 0.5f;
        for (int i = 1; i <= m_220; i++)
        {
            rglWidget_base *widget = m_1a0[i - 1];
            widget->set_position(rglVec2{half - widget->layout_size.x * 0.5f, top - (float)i * 0.04f});
        }
        rglScrollable_widget *list = (rglScrollable_widget *)m_278;
        list->f_830->set_size(rglVec2{width + 0.1f, top});
        list->update_sliders();
    }

  private:
    void *m_150;               // 0x150
    void *presentation;        // 0x158
    void *presentation_backup; // 0x160
    char pad_168[0x1a0 - 0x168];
    rglWidget_base *m_1a0[16]; // 0x1a0 the sixteen option widgets
    int m_220;                 // 0x220 number of options filled in
    int m_224[16];             // 0x224 menu item index behind each widget
    char pad_264[0x270 - 0x264];
    rglScrollable_widget *m_270; // 0x270 header list
    rglScrollable_widget *m_278; // 0x278 option list
};

#endif