// Free functions: Steam Workshop item helpers.

#include "../rgl/rgl_string.h"

rglString get_title_of_workshop_item(rglString title)
{
    int pos = title.search_string(rglString(" (Steam Workshop)"), 0);
    return title.get_substring(0, pos);
}