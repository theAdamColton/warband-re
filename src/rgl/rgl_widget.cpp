// rglWidget_base: out-of-line members.

#include "rgl_widget.h"
#include "rgl_container_widget.h"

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

void rglWidget_base::_vpad42() {}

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
