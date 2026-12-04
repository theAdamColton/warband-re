#ifndef WBRE_SAVE_GAME_H
#define WBRE_SAVE_GAME_H

#include "language_manager.h"
#include "game.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_string.h"

#include <cerrno>
#include <string.h>

#include <sys/stat.h>
#include <sys/types.h>

extern "C" char *__strcpy_chk(char *dest, const char *src, unsigned long long size);
extern "C" char *__strcat_chk(char *dest, const char *src, unsigned long long size);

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

inline void build_save_game_name(char *buf, int slot, char const *postfix)
{
    char dir[260];
    rgl_snprintf(dir, 260, "");
    int size = 260;
    basic_game.fill_personal_savegames_filename(dir, size);
    rgl_snprintf(buf, 512, "%s%s", dir, postfix);

    char path[260];
    __strcpy_chk(path, buf, 260);

    char mkdir_buf[260] = "";
    const char *sep = "/";
    char *token = strtok(path, sep);
    while (token)
    {
        __strcat_chk(mkdir_buf, sep, 260);
        __strcat_chk(mkdir_buf, token, 260);
        mkdir(mkdir_buf, 0777);
        (void)strerror(errno);
        token = strtok(NULL, sep);
    }

    rgl_snprintf(buf, 512, "%s%s/sg%d%d.sav", dir, postfix, slot / 10, slot % 10);
}

#endif