// rglContainer_widget: out-of-line members.

#include "rgl_container_widget.h"

#include "../../include/rgl_window_manager.h"

// WBRE_EQUIV _ZN19rglContainer_widget14is_over_widgetEPK14rglWidget_baseRK7rglVec2: same aspect-correction logic; GCC uses a different xmm register allocation for the ratio/scale temporaries and lays the scale-factor branches out differently (449 vs 440 bytes).
bool rglContainer_widget::is_over_widget(const rglWidget_base *child, const rglVec2 &pos)
{
    if (rgl_window_manager.m_4ea0 && (rgl_window_manager.m_4ea1 || rgl_window_manager.m_feb8 <= 0.5f))
    {
        float h = (float)rgl_window_manager.m_client_height;
        float w = (float)rgl_window_manager.m_c38;
        float ratio = w / (h / rgl_window_manager.m_c00);
        float sx = ratio;
        float sy;
        if (!rgl_window_manager.m_4ea2)
        {
            if (ratio >= 1.0f)
            {
                sy = 1.0f;
            }
            else
            {
                sx = 1.0f;
                sy = h / (w * rgl_window_manager.m_c00);
            }
        }
        else
        {
            if (ratio >= 1.3333f)
            {
                sx = ratio / 1.3333f;
                sy = 1.0f;
            }
            else
            {
                sx = 1.0f;
                sy = (h / (w * rgl_window_manager.m_c00)) * 1.3333f;
            }
        }
        float x = sx * (pos.x - 0.5f) + 0.5f;
        float y = sy * (pos.y - 0.375f) + 0.375f;
        return x >= child->position.x + child->size_min.x && x < child->position.x + child->layout_size.x &&
               y >= child->position.y + child->size_min.y && y < child->position.y + child->layout_size.y;
    }
    return pos.x >= child->position.x + child->size_min.x &&
           pos.x < child->position.x + child->layout_size.x &&
           pos.y >= child->position.y + child->size_min.y && pos.y < child->position.y + child->layout_size.y;
}
