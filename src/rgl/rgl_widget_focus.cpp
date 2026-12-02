// rglWidget_base::focus_released - in separate TU to prevent devirtualization.

#include "rgl_widget.h"

#include "../../include/rgl_window_manager.h"

void rglWidget_base::focus_released()
{
    rgl_window_manager.m_18 = nullptr;
}
