// Free functions: module directory path helpers.

#include "../rgl/rgl_string.h"

extern bool is_selected_module_from_steam; // 0x20fd598
extern rglString selected_module_name;     // 0x20fd6e0

rglString get_path_of_workshop_item(rglString name);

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