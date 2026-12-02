// Free (non-class) runtime helper functions for the rgl engine.

#include <cstring>
#include <vector>

#include "rgl_gl_common.h"
#include "rgl_string.h"

static int rgl_cur_tick_no;

void rgl_scan_folder(rglString const &, rglString const &, bool, std::vector<rglString> &)
{
    rgl_get_thread_id();
}

void rgl_scan_folder_begins_with(rglString const &, rglString const &, rglString const &, bool,
                                 std::vector<rglString> &)
{
    rgl_get_thread_id();
}

void rgl_increment_cur_tick_no()
{
    rgl_cur_tick_no++;
}

void rgl_mem_copy(void *dest, void *src, int size)
{
    memcpy(dest, src, size);
}
