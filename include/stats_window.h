#ifndef WBRE_STATS_WINDOW_H
#define WBRE_STATS_WINDOW_H

#include "basic_game.h"
#include "game.h"
#include "game_window.h"
#include "language_manager.h"
#include "rgl_window_manager.h"
#include "script.h"
#include "../src/rgl/rgl_board_widget.h"
#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_popup.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_vec.h"
#include "../src/rgl/rgl_widget.h"

// Forward declarations keep the original's out-of-line calls (the definitions
// in widget_create.h would otherwise be inlined into activate()).
rglPopup *widget_create_root_window(rglString const &name, bool with_mesh);
rglWidget_base *create_medium_button(rglContainer_widget *, const rglString &, float, float, float);
rglWidget_base *create_longer_button(rglContainer_widget *, const rglString &, float, float, float);

class Stats_window : public Game_window
{
  public:
    ~Stats_window() {}

    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    // WBRE_WIP _ZN12Stats_window8activateEv: implemented and checked against the 0xf6f500 disasm (call
    // sequence, struct offsets, float constants, the trace_scripts && same_as ? (18<<16)|trace_flags : -1
    // computation and every vtable slot); not a byte-match because GCC 5.4 keeps this in r13 instead of the
    // target's r12, schedules the rglString temporaries into different stack slots and inlines the cold /
    // exception paths where the target lays them out (1353 vs 1407 bytes), and keeps set_text_color a plain
    // slot call where the target guards slot==rglWidget_base::set_text_color and inlines the body. equiv.py
    // cannot verify it either: the set_mesh vtable read dereferences the widget_create_root_window return
    // before any branch, so the sandbox faults in block 1 (1/30 target blocks, below the >=2 threshold).
    void activate()
    {
        rgl_window_manager.clear_all();
        m_150 = widget_create_root_window(rglString("stats"), false);
        rglMesh *mesh = rgl_rm.get_mesh(rglString("meeting_window"))->create_copy();
        // Slot cast: the original made a plain indirect set_mesh() call.
        typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
        set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)m_150))[0x120 / sizeof(void *)];
        set_mesh(m_150, RGL_WIDGET_MESH_0, mesh);

        const rglString &done = language_manager.get_text(rglString("ui_done"));
        m_158 = create_medium_button(m_150, done, 0.7f, 0.09f, 0.04f);
        m_168 = 0;
        m_160 = 0;
        m_178 = -1;
        m_17c = -1;
        const rglString &export_text = language_manager.get_text(rglString("ui_export_character"));
        m_168 = create_longer_button(m_150, export_text, 0.5f, 0.6f, 0.04f);
        const rglString &import_text = language_manager.get_text(rglString("ui_import_character"));
        m_160 = create_longer_button(m_150, import_text, 0.5f, 0.5f, 0.04f);

        rglString board_name = m_150->m_318 + rglString("_text");
        rglWidget_base *board = new rglBoard_widget(board_name);
        m_170 = board;

        board->local_position.x = 0.05f;
        board->local_position.y = 0;
        rglWidget_base *parent = board->parent;
        if (parent != 0)
            parent->update_child(board);
        else
            board->position = board->local_position;
        // Slot casts: the original made plain indirect calls (the weak virtual
        // bodies would otherwise be inlined against the fresh board's type).
        typedef void (*update_children_fn)(rglWidget_base *);
        ((update_children_fn *)(*(void ***)board))[0xe8 / sizeof(void *)](board);
        board->set_size(rglVec2{0.43f, 0.63f});
        typedef void (*set_text_size_fn)(rglWidget_base *, rglVec2 const &);
        ((set_text_size_fn *)(*(void ***)board))[0x100 / sizeof(void *)](board, rglVec2{0.02f, 0.02f});
        unsigned int color = 0xff000000;
        typedef void (*set_text_color_fn)(rglWidget_base *, unsigned int const &);
        ((set_text_color_fn *)(*(void ***)board))[0x180 / sizeof(void *)](board, color);
        board->set_text(rglString(""));

        // One line per unit slot, filled by the module's stats hook.
        for (int i = 0; i < 10; i++)
        {
            basic_game.m_810 = "";
            int trace;
            if (cur_game->trace_scripts != 0 &&
                script_manager.scripts[18].name.same_as(cur_game->trace_script_name))
                trace = (18 << 16) | cur_game->trace_flags;
            else
                trace = -1;
            int num_params = 2;
            if (script_manager.game_scripts[18] >= 0)
            {
                long long params[2];
                params[0] = i;
                params[1] = 0;
                script_manager.scripts[script_manager.game_scripts[18]].statement_block.run_aux(
                    0x200000, 0, num_params, params, trace);
            }
            // Slot cast: the original made a plain indirect add_extra_text() call.
            typedef void (*add_extra_text_fn)(rglWidget_base *, rglString const &, rglVec2 const &);
            ((add_extra_text_fn *)(*(void ***)board))[0x1b0 / sizeof(void *)](
                board, basic_game.m_810, rglVec2{0.0f, 0.63f - (float)i * 0.03f});
        }
        // Slot cast: the original made a plain indirect add_child() call.
        typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
        add_child_fn add_child = ((add_child_fn *)(*(void ***)m_150))[0x1e8 / sizeof(void *)];
        add_child(m_150, board);
    }

  private:
    rglPopup *m_150;       // 0x150 root window
    rglWidget_base *m_158; // 0x158 done button
    rglWidget_base *m_160; // 0x160 import button
    rglWidget_base *m_168; // 0x168 export button
    rglWidget_base *m_170; // 0x170 stats board
    int m_178;             // 0x178
    int m_17c;             // 0x17c
};

#endif