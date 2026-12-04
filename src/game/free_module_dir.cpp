// Free functions: module directory path helpers.

#include <vector>

#include "../rgl/rgl_string.h"

extern bool is_selected_module_from_steam; // 0x20fd598
extern rglString selected_module_name;     // 0x20fd6e0

struct SteamWorkshopItem
{
    char a[0x106];
    char title[38]; // offset 0x106; item path starts at offset 2
    char pad[0x218 - 0x106 - 38];
};
std::vector<SteamWorkshopItem> *get_workshop_items();

// WBRE_EQUIV _Z25get_path_of_workshop_item9rglString: loop iterated with a
// 0x218-stride pointer instead of the byte-index + magic-multiply size
// comparison; identical behaviour, different codegen only.
rglString get_path_of_workshop_item(rglString name)
{
    int pos = name.search_string(rglString(" (Steam Workshop)"), 0);
    if (pos >= 0)
    {
        name = name.get_substring(0, pos);
    }
    rglString path;
    for (std::size_t i = 0; i < get_workshop_items()->size(); i++)
    {
        rglString title(((char *)get_workshop_items()->data()) + i * sizeof(SteamWorkshopItem) + 0x106);
        if (title == name)
        {
            path = ((char *)get_workshop_items()->data()) + i * sizeof(SteamWorkshopItem) + 2;
        }
    }
    return path;
}

void append_module_dir_path(rglString &dir)
{
    if (is_selected_module_from_steam)
    {
        dir = get_path_of_workshop_item(selected_module_name);
        dir.append(rglString("/"));
    }
    else
    {
        dir = "";
        dir.append(rglString("Modules/"));
        dir.append(selected_module_name);
        dir.append(rglString("/"));
    }
}