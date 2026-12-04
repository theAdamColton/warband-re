// rglWidget_base: out-of-line members.

#include "rgl_widget.h"
#include "rgl_container_widget.h"

#include "../../include/basic_game.h"
#include "../../include/rgl_window_manager.h"

rglWidget_base::~rglWidget_base()
{
    if (tooltip_state == 2)
        rgl_window_manager.set_overlay_mesh(0, true);
    for (int i = 0; i < 10; i++)
    {
        if (meshes[i])
        {
            delete meshes[i];
            meshes[i] = 0;
        }
    }
}

void rglWidget_base::add_tooltip(const rglString &text)
{
    tooltip_text = text;
}

void rglWidget_base::focus_obtained()
{
    if (rgl_window_manager.m_18 != this && rgl_window_manager.m_18 != nullptr)
        rgl_window_manager.m_18->focus_released();
    if (rgl_window_manager.m_18 != this)
        rgl_window_manager.m_18 = this;
}

void rglWidget_base::set_position(const rglVec2 &p)
{
    local_position = p;
    if (parent)
        parent->update_child(this);
    else
        position = local_position;
    update_children();
}

void rglWidget_base::set_size(const rglVec2 &s)
{
    layout_size = s;
    if (parent)
        parent->update_child(this);
}

void rglWidget_base::set_size_min(const rglVec2 &s)
{
    size_min = s;
    if (parent)
        parent->update_child(this);
}

void rglWidget_base::tick_tooltip()
{
    if (tooltip_state == 1)
        if ((float)((long long)rgl_cur_msec[timer_188.type] - (long long)timer_188.start_msec) / 100000.0f >
            1.0f)
            open_tooltip();
}

// WBRE_EQUIV _ZN14rglWidget_base12open_tooltipEv: same operations and calls; only the scheduling of the mouse.x/min.x load and subtraction versus the mouse.y expression differs
void rglWidget_base::open_tooltip()
{
    if (basic_game.m_81d1)
        return;
    tooltip_state = 2;
    rgl_window_manager.m_4e74 = true;
    rgl_window_manager.set_overlay_mesh(0, true);
    rgl_window_manager.add_overlay_mesh_line(tooltip_text, 0.02f, 0xffffffff, true);
    rglVec3 min;
    rglVec3 max;
    rgl_window_manager.m_overlay_mesh->compute_bounding_box(min, max, false);
    rglVec2 pos;
    pos.y = rgl_window_manager.m_mouse_pos.y - min.y + 0.01f;
    pos.x = rgl_window_manager.m_mouse_pos.x - min.x + 0.01f;
    rgl_window_manager.set_overlay_mesh_position(pos, 0);
}

void rglWidget_base::move_position(const rglVec2 &delta)
{
    local_position.x += delta.x;
    local_position.y += delta.y;
    if (parent)
        parent->update_child(this);
    else
        position = local_position;
    update_children();
}

void rglWidget_base::handle_tasks()
{
    if (((unsigned int)f_dc & task_condition) == 0)
    {
        f_dc = 0;
        return;
    }
    if (task & 1)
        value_i++;
    else if (task & 2)
        value_i--;
    if (f_2fc > value_i)
        value_i = f_2fc;
    else if (f_300 < value_i)
        value_i = f_300;
    if ((task & 3) != 0)
        rgl_window_manager.m_4e99 = 1;
    f_dc = 0;
}
