#ifndef WBRE_SAVE_GAME_H
#define WBRE_SAVE_GAME_H

#include "language_manager.h"
#include "game.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_string.h"

extern void save_current_game(int slot, rglString *file_name);

inline void quick_save_game()
{
    int color = -1;
    {
        rglString text("ui_quick_saving");
        const rglString &label = language_manager.get_text(text);
        rgl_window_manager.post_message_line(label, color, false);
    }
    save_current_game(-1, 0);
}

inline void auto_save_game()
{
    if (cur_game->field_778 != 0)
        return;
    int color = -1;
    {
        rglString text("ui_autosaving");
        const rglString &label = language_manager.get_text(text);
        bool notify = false;
        rgl_window_manager.post_message_line(label, color, notify);
    }
    save_current_game(-1, 0);
}

#endif