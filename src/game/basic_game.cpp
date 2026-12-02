// Basic_game method implementations.

#include "../../include/basic_game.h"
#include "../rgl/rgl_string.h"

void Basic_game::subprocess_text_for_ru(rglString &s) {}

void Basic_game::subprocess_text_for_ru(char *s) {}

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
        if ((*name[i] < 'a' || *name[i] > 'z') && (*name[i] < 'A' || *name[i] > 'Z') &&
            (*name[i] < '0' || *name[i] > '9') && *name[i] != '_' && *name[i] != '[' && *name[i] != ']' &&
            *name[i] != '*' && *name[i] != '-' && *name[i] != '~')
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
        if ((*name[i] < 'a' || *name[i] > 'z') && (*name[i] < 'A' || *name[i] > 'Z') &&
            (*name[i] < '0' || *name[i] > '9') && *name[i] != '_')
            return false;
    }
    return true;
}
