// Basic_game method implementations.

#include "../../include/basic_game.h"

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
