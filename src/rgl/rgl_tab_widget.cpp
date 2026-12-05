// rglTab_widget: out-of-line members.

#include "rgl_tab_widget.h"

#include "../../include/rgl_window_manager.h"

// Shared container event handling (rglContainer_widget::handle_event's body,
// which the original translation unit inlined here as this static helper).
bool rgl_tab_widget_container_dispatch(rglContainer_widget *self, rglWindow_event e)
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

// WBRE_EQUIV _ZN13rglTab_widget12handle_eventE15rglWindow_event: same tab hit-test loop, click
// sound, m_index update, add_event(0x10000) on selection change and container dispatch fallback;
// the target speculatively devirtualizes is_over_widget (vtable[0x200] guard + direct call) and
// add_event (vtable[0xc0] guard + inlined base body), our GCC 5.4 emits plain indirect calls, and
// the flags&3 branch polarity/basic-block placement differs (279 vs 337 bytes)
bool rglTab_widget::handle_event(rglWindow_event e)
{
    bool result = false;
    if (e == (rglWindow_event)0x10)
    {
        for (size_t i = 0; i < m_items.size(); i++)
        {
            rglTab_control_widget *item = m_items[i];
            if (is_over_widget(item, rgl_window_manager.m_mouse_pos))
            {
                rgl_window_manager.play_click_sound();
                m_index = item->f_318;
                break;
            }
        }
        result = true;
        if (m_selected_index != m_index)
            add_event((rglWindow_event)0x10000);
    }
    if (!(flags & 3))
    {
        if (rgl_tab_widget_container_dispatch(this, e))
            result = true;
    }
    return result;
}