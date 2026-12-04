// rglWidget_base::handle_event - in a separate TU so open_tooltip/handle_tasks
// stay virtual calls (the original does not inline them here).

#define WBRE_NO_INLINE_SET_OVERLAY_MESH

#include "rgl_widget.h"

#include "../../include/rgl_window_manager.h"

// WBRE_EQUIV _ZN14rglWidget_base12handle_eventE15rglWindow_event: identical logic/calls; GCC places the two cold paths (overlay-timeout vs timer re-arm) in opposite order, costing one extra nop/size 458 vs 453
bool rglWidget_base::handle_event(rglWindow_event e)
{
    if ((e & 2) && tooltip_text.get_length() > 0)
    {
        if (rgl_window_manager.m_overlay_mesh != 0 ||
            (float)((long long)rgl_cur_msec[rgl_window_manager.m_overlay_timer_type] -
                    (long long)rgl_window_manager.m_overlay_start_msec) /
                    100000.0f <
                0.1001f)
        {
            open_tooltip();
        }
        else
        {
            tooltip_state = 1;
            timer_188.start_msec = rgl_cur_msec[timer_188.type];
        }
    }
    if (e & 4)
    {
        if (tooltip_state == 2 && !rgl_window_manager.m_4e74)
            rgl_window_manager.set_overlay_mesh(0, true);
        tooltip_state = 0;
    }
    if (e & 0x10)
    {
        unsigned long now = rgl_cur_msec[timer_08.type];
        if ((float)((long long)now - (long long)timer_08.start_msec) / 100000.0f < 0.4f)
        {
            add_event((rglWindow_event)0x40000);
            timer_08.start_msec = rgl_cur_msec[timer_08.type] - 100000;
        }
        else
        {
            timer_08.start_msec = now;
        }
    }
    add_event(e);
    handle_tasks();
    return false;
}
