// rglCombo_label_widget: out-of-line members.

#include "rgl_combo_label_widget.h"

#include "../../include/rgl_window_manager.h"

bool rgl_container_handle_event_impl(rglContainer_widget *self, rglWindow_event e);

// WBRE_EQUIV _ZN21rglCombo_label_widget12handle_eventE15rglWindow_event: original inlined the shared container handle_event helper (target calls 0xdcd850); ours calls the same logic out of line, so only frame/relocation layout differs
bool rglCombo_label_widget::handle_event(rglWindow_event e)
{
    bool result = false;
    if (e == (rglWindow_event)0x10)
    {
        if (is_over_widget(m_left, rgl_window_manager.m_mouse_pos) ||
            is_over_widget(m_right, rgl_window_manager.m_mouse_pos))
        {
            if (is_over_widget(m_left, rgl_window_manager.m_mouse_pos))
            {
                if (m_400)
                    set_value_i(value_i - 1);
                else
                    set_value_i(value_i + 1);
            }
            else
            {
                if (m_400)
                    set_value_i(value_i + 1);
                else
                    set_value_i(value_i - 1);
            }
            m_label->add_event((rglWindow_event)0x10000);
            add_event((rglWindow_event)0x10000);
            result = true;
        }
    }
    if ((flags & 3) == 0 && rgl_container_handle_event_impl(this, e))
        result = true;
    return result;
}

// Shared container event handling (rglContainer_widget::handle_event's body,
// which the original translation unit inlined here as this static helper).
bool rgl_container_handle_event_impl(rglContainer_widget *self, rglWindow_event e)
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
