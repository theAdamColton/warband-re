// Basic_game method implementations.

#include "../../include/basic_game.h"
#include "../../include/game_script.h"
#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_snprintf.h"
#include "../rgl/rgl_string.h"

#include <cerrno>
#include <cstdlib>
#include <string.h>

#include <sys/stat.h>
#include <sys/types.h>

extern "C" char *__strcpy_chk(char *dest, const char *src, unsigned long long size);
extern "C" char *__strcat_chk(char *dest, const char *src, unsigned long long size);

// WBRE_EQUIV _ZN10Basic_game12process_textERK9rglStringRKb: cold exception-cleanup blocks are laid out in a different order and the get_url_encoded argument registers are set up in a different order; hot path, control flow and results are identical.
rglString Basic_game::process_text(const rglString &text, const bool &url_encode)
{
    rglString out;
    rglString accum;
    int i = 0;
    while (i < text.length)
    {
        if (text[i] == '{')
        {
            accum = "";
            i++;
            if (i < text.length)
            {
                int depth = 0;
                bool valid = true;
                for (;;)
                {
                    if (text[i] == '}' && depth <= 0)
                        break;
                    if (text[i] == '{')
                        depth++;
                    else if (text[i] == '}')
                        depth--;
                    else
                        valid = false;
                    accum.append(text[i]);
                    i++;
                    if (i >= text.length)
                        break;
                }
                if (!valid)
                {
                    rglString token = process_token(accum, out);
                    if (url_encode)
                        out.append(token.get_url_encoded(false));
                    else
                        out.append(token);
                }
            }
            i++;
        }
        else if (text[i] == '^')
        {
            out.append('\n');
            i++;
        }
        else
        {
            out.append(text[i]);
            i++;
        }
    }
    return out;
}

void Basic_game::subprocess_text_for_ru(rglString &s) {}

void Basic_game::subprocess_text_for_ru(char *s) {}

void Basic_game::_fill_local_application_filename(char *buf, int const &size)
{
    char home[260];
    __strcpy_chk(home, getenv("HOME"), 260);

    char base[260];
    rgl_snprintf(base, sizeof(base), "%s/%s", home, ".mbwarband");

    char path[260];
    __strcpy_chk(path, base, 260);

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

    __strcpy_chk(home, buf, 260);
    rgl_snprintf(buf, sizeof(base), "%s/%s", base, home);
}

void Basic_game::fill_personal_common_filename(char *buf, int const &size)
{
    char home[260];
    __strcpy_chk(home, getenv("HOME"), 260);

    char base[260];
    rgl_snprintf(base, sizeof(base), "%s/%s", home, ".mbwarband");

    char path[260];
    __strcpy_chk(path, home, 260);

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

    rgl_snprintf(base, sizeof(base), "%s", buf);
    rgl_snprintf(buf, 260, "%s/%s/%s", home, ".mbwarband", base);
}

void Basic_game::fill_personal_savegames_filename(char *buf, int const &size)
{
    char home[260];
    __strcpy_chk(home, getenv("HOME"), 260);

    char base[260];
    rgl_snprintf(base, sizeof(base), "%s/%s", home, ".mbwarband/Savegames");

    char path[260];
    __strcpy_chk(path, home, 260);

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

    rgl_snprintf(base, sizeof(base), "%s", buf);
    rgl_snprintf(buf, 260, "%s/%s/%s", home, ".mbwarband/Savegames", base);
}

void Basic_game::fill_personal_scenes_filename(char *buf, int const &size)
{
    char home[260];
    __strcpy_chk(home, getenv("HOME"), 260);

    char base[260];
    rgl_snprintf(base, sizeof(base), "%s/%s", home, ".mbwarband/SceneObj");

    char path[260];
    __strcpy_chk(path, base, 260);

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

    rgl_snprintf(base, sizeof(base), "%s", buf);
    rgl_snprintf(buf, size, "%s/.mbwarband/SceneObj/%s", home, base);
}

void Basic_game::fill_personal_screenshots_filename(char *buf, int const &size)
{
    char home[260];
    __strcpy_chk(home, getenv("HOME"), 260);

    char base[260];
    rgl_snprintf(base, sizeof(base), "%s/.mbwarband/%s/Screenshots", home, m_0.char_p());

    char path[260];
    __strcpy_chk(path, base, 260);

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

    rgl_snprintf(base, sizeof(base), "%s", buf);
    rgl_snprintf(buf, 260, "%s/.mbwarband/%s/Screenshots/%s", home, m_0.char_p(), base);
}

void Basic_game::fill_personal_characters_filename(char *buf, const int &i)
{
    char home[260];
    __strcpy_chk(home, getenv("HOME"), 260);

    char base[260];
    rgl_snprintf(base, sizeof(base), "%s/.mbwarband/%s Characters", home, m_0.char_p());

    char path[260];
    __strcpy_chk(path, base, 260);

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

    rgl_snprintf(base, sizeof(base), "%s", buf);
    rgl_snprintf(buf, 260, "%s/.mbwarband/%s Characters/%s", home, m_0.char_p(), base);
}

void Basic_game::fill_character_filename_old(char *buf, const int &i)
{
    fill_personal_characters_filename(buf, i);
}

bool Basic_game::is_mission_object_meta_type_spawned_item(const int &i)
{
    return (unsigned)(i - 6) <= 2;
}

// A user name is at most 49 characters of letters, digits and _[]*-~.
bool Basic_game::is_valid_username(const rglString &name)
{
    if (name.get_length() > 49)
        return false;
    for (int i = 0; i < name.get_length(); i++)
    {
        if ((name[i] < 'a' || name[i] > 'z') && (name[i] < 'A' || name[i] > 'Z') &&
            (name[i] < '0' || name[i] > '9') && name[i] != '_' && name[i] != '[' && name[i] != ']' &&
            name[i] != '*' && name[i] != '-' && name[i] != '~')
            return false;
    }
    return true;
}

bool Basic_game::is_valid_password(const rglString &name)
{
    if (name.get_length() > 49)
        return false;
    for (int i = 0; i < name.get_length(); i++)
    {
        if ((name[i] < 'a' || name[i] > 'z') && (name[i] < 'A' || name[i] > 'Z') &&
            (name[i] < '0' || name[i] > '9') && name[i] != '_')
            return false;
    }
    return true;
}

FILE *Basic_game::open_personal_common_file(char *a, char *b)
{
    char home[260];
    __strcpy_chk(home, getenv("HOME"), 260);

    char base[260];
    rgl_snprintf(base, sizeof(base), "%s/%s", home, ".mbwarband");

    char path[260];
    __strcpy_chk(path, home, 260);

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

    rgl_snprintf(base, sizeof(base), "%s/%s/%s", home, ".mbwarband", a);
    FILE *f = fcaseopen(base, b);
    (void)strerror(errno);
    return f;
}

FILE *Basic_game::_open_local_application_file(char *a, char *b)
{
    char home[260];
    __strcpy_chk(home, getenv("HOME"), 260);

    char base[260];
    rgl_snprintf(base, sizeof(base), "%s/%s", home, ".mbwarband");

    char path[260];
    __strcpy_chk(path, home, 260);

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

    rgl_snprintf(base, sizeof(base), "%s/%s/%s", home, ".mbwarband", a);
    return fcaseopen(base, b);
}

// Whether per-player ping samples are shown (toggled by the show_ping_samples
// command line option).
bool show_ping_samples_enabled;

void Basic_game::process_command_line(rglString &command)
{
    rglString lowered(command);
    lowered.convert_to_lowercase();
    if (rgl_config.m_0xd0 != 0)
    {
        if (command == "cheatmenu")
        {
            cur_game->run_game_script(4, 1, 0);
        }
        else if (command == "nocheatmenu")
        {
            cur_game->run_game_script(4, 0, 0);
        }
        else if ((char)command.begins_with(rglString("show_ping_samples")) != 0)
        {
            int last = command.get_length() - 1;
            if (command[last] == '1')
                show_ping_samples_enabled = true;
            else if (command[last] == 's')
                show_ping_samples_enabled = !show_ping_samples_enabled;
            else
                show_ping_samples_enabled = false;
        }

        vec_82a8.push_back(command);
        basic_game.field_82c0 = (int)vec_82a8.size() - 1;
    }
}
