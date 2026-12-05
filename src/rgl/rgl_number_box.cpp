// rglNumber_box: out-of-line members.

#include "rgl_number_box.h"

#include "../../include/rgl_window_manager.h"

// Shared container event handling (rglContainer_widget::handle_event's body, which the original
// translation unit inlined here as this helper so the tail call stays within this TU).
bool rgl_number_box_container_dispatch(rglContainer_widget *self, rglWindow_event e)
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

// WBRE_EQUIV _ZN13rglNumber_box12handle_eventE15rglWindow_event: same spin-button event handling
// (button hit-test, press/release tracking, elapsed-time step acceleration 1/3/10/50, value clamp to
// f_2fc/f_300, set_value_i + add_event(0x10000), container-dispatch fallback); the target
// speculatively devirtualizes is_over_widget (vtable[0x200] guard + direct call) and uses absolute
// rgl_window_manager addressing, while our GCC 5.4 emits plain indirect calls + GOT addressing and
// pools the float constants in a different order (596 vs 699 bytes; the container
// dispatch is a local helper here, as in rgl_tab_widget / rgl_combo_label_widget)
bool rglNumber_box::handle_event(rglWindow_event e)
{
    int step = 1;

    if (e == (rglWindow_event)0x10)
    {
        if (is_over_widget(m_button_up, rgl_window_manager.m_mouse_pos) ||
            is_over_widget(m_button_down, rgl_window_manager.m_mouse_pos))
        {
            if (m_pressed)
                goto tick;
            m_pressed = true;
            m_elapsed = 0.0f;
            m_last_msec = rgl_cur_msec[m_msec_type];
            goto apply;
        }
        goto tick;
    }
    else if (e == (rglWindow_event)8)
    {
        m_pressed = false;
        goto final;
    }
    else if (e == (rglWindow_event)4)
    {
        if (!is_over_widget(this, rgl_window_manager.m_mouse_pos))
        {
            m_pressed = false;
            goto final;
        }
    }

tick:
    if (m_pressed)
    {
        float elapsed = (float)(long)(rgl_cur_msec[m_msec_type] - m_last_msec) / 100000.0f;
        if (elapsed > 0.5f && elapsed - m_elapsed >= 0.1f)
        {
            m_elapsed = elapsed;
            if (elapsed > 2.5f)
            {
                if (elapsed > 5.0f)
                    step = elapsed <= 7.5f ? 10 : 50;
                else
                    step = 3;
            }
        }
        else
            goto final;
    }
    else
        goto final;

apply:
    {
        int v;
        if (is_over_widget(m_button_up, rgl_window_manager.m_mouse_pos))
        {
            v = m_widget->value_i + step;
            if (v > m_widget->f_300)
                v = m_widget->f_300;
        }
        else
        {
            v = m_widget->value_i - step;
            if (v < m_widget->f_2fc)
                v = m_widget->f_2fc;
        }
        m_widget->set_value_i(v);
        m_widget->add_event((rglWindow_event)0x10000);
    }

final:
    if (flags & 3)
        return false;
    return rgl_number_box_container_dispatch(this, e);
}