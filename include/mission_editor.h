// Reconstructed mission-editor "leave edit mode" helper: clears the editor
// entity visibility and editor state, asks about unsaved changes, and
// optionally transfers the edited terrain to Havok.

#ifndef WBRE_MISSION_EDITOR_H
#define WBRE_MISSION_EDITOR_H

#include "../src/rgl/rgl_string.h"
#include "game.h"
#include "game_screen.h"
#include "language_manager.h"
#include "mission.h"
#include "rgl_window_manager.h"
#include "terrain_gen_window.h"
#include "terrain_generator.h"
#include "yes_no_window.h"

// WBRE_EQUIV _Z15leave_edit_modeb: GCC 5 assigns the three rglString stack
// slots in ascending address order (first-declared at rsp) where the target
// has them descending (first-declared at rsp+0x140), and schedules the
// dirty-branch flag stores around the first string's address setup
// differently; instruction sequence and semantics are identical.
inline void leave_edit_mode(bool terrain_changed)
{
    cur_game->m_19634 = 0;
    cur_game->m_1963c = 0;
    cur_game->m_19660 = -1;
    cur_game->m_19664 = -1;
    cur_game->m_19668 = -1;
    cur_game->m_1966c = -1;
    cur_mission->edit_cursor->f_170 = 0;
    cur_mission->edit_sel_marker->f_170 = 0;
    cur_mission->edit_object->f_170 = 0;
    if (cur_mission->edit_marker_entity)
        cur_mission->edit_marker_entity->f_170 = 0;
    if (cur_mission->edit_entity)
        cur_mission->edit_entity->f_170 = 0;
    if (cur_game->m_197ac)
    {
        cur_game->m_197ac = 0;
        *(int *)(rgl_dt + 6) = -1;
        {
            rglString no_key("ui_no_discard_changes");
            const rglString &no_text = language_manager.get_text(no_key);
            rglString yes_key("ui_yes_save");
            const rglString &yes_text = language_manager.get_text(yes_key);
            rglString prompt_key("ui_question_save_changes");
            const rglString &prompt_text = language_manager.get_text(prompt_key);
            ((Yes_no_window *)game_screen.window(0))
                ->setup_simple_question(prompt_text, yes_text, no_text, &*(int *)(rgl_dt + 6));
        }
        game_screen.push_active_window(0);
        cur_game->m_19634 = 0;
    }
    cur_game->m_197f0 = 0;
    if (terrain_changed)
        ((Terrain_generator *)&terrain_gen)->transfer_to_havok();
}

#endif // WBRE_MISSION_EDITOR_H