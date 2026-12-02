// rglWidget_base: out-of-line members.

#include "rgl_widget.h"

#include "../../include/rgl_window_manager.h"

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
