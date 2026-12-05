// rglContainer_widget: out-of-line members.

#include "rgl_container_widget.h"
#include "rgl_popup.h"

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

// Shared container event handling (rglContainer_widget::handle_event's body).
char rgl_container_dispatch_event(rglContainer_widget *self, rglWindow_event e)
{
    bool result = false;
    if ((e & 7) == 0)
    {
        for (int i = (int)self->m_children.size() - 1; i >= 0; i--)
        {
            rglWidget_base *child = self->m_children[i];
            if ((child->flags & 3) == 0 && self->is_over_widget(child, rgl_window_manager.m_mouse_pos))
            {
                result = child->handle_event(e);
                if (result)
                    break;
            }
        }
    }
    else
    {
        bool over_children = (((unsigned int)e >> 2) ^ 1) & 1;
        for (std::vector<rglWidget_base *>::iterator it = self->m_children.begin();
             it != self->m_children.end(); ++it)
        {
            rglWidget_base *child = *it;
            if (child->flags & 3)
                continue;
            bool over = self->is_over_widget(child, rgl_window_manager.m_mouse_pos);
            if (!over_children || !over)
            {
                if (child->highlighted)
                {
                    child->handle_event((rglWindow_event)4);
                    child->highlighted = false;
                }
            }
            else if (!child->highlighted)
            {
                child->handle_event((rglWindow_event)2);
                child->highlighted = true;
            }
            else
            {
                child->handle_event((rglWindow_event)1);
            }
        }
    }
    if (self->rglWidget_base::handle_event(e))
        result = true;
    return result;
}

// WBRE_EQUIV _ZN19rglContainer_widget12handle_eventE15rglWindow_event: same logic (skip children, run the container event impl, else return false); GCC inverts the flags&3 branch polarity and the tail-jmp targets the shared impl symbol instead of 0xdcd850
bool rglContainer_widget::handle_event(rglWindow_event e)
{
    if (flags & 3)
        return false;
    return rgl_container_dispatch_event(this, e);
}

// WBRE_EQUIV _ZN19rglContainer_widget12handle_tasksEv: identical logic (scan children for event bit
// 0x10000, set owner's value_i to the index, fire owner's handle_event, then the base handle_tasks);
// the target calls set_value_i unconditionally through the vtable while ours speculatively
// devirtualizes it (vtable-entry compare against rglWidget_base::set_value_i with a virtual-call
// fallback for overrides), plus different register allocation/scheduling.
void rglContainer_widget::handle_tasks()
{
    if ((f_dc & (int)task_condition) != 0 && (task & 4) != 0 && f_2f0)
    {
        int found = -1;
        for (size_t i = 0; i < m_children.size(); i++)
        {
            if (m_children[i]->check_event((rglWindow_event)0x10000))
                found = (int)i;
        }
        rglWidget_base *owner = (rglWidget_base *)f_2f0;
        if (found != -1)
            owner->set_value_i(found);
        owner->handle_event((rglWindow_event)0x10000);
    }
    rglWidget_base::handle_tasks();
}

bool rglPopup::handle_event(rglWindow_event e)
{
    if (rglContainer_widget::handle_event(e))
        return true;
    if (!f_3cc)
        return false;
    if (!(e & 0x10))
        return false;
    rgl_window_manager.m_4e99 = true;
    return true;
}
