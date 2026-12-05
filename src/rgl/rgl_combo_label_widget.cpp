// rglCombo_label_widget: out-of-line members.

#include "rgl_combo_label_widget.h"

#include "../../include/rgl_window_manager.h"
#include "rgl_entity.h"
#include "rgl_resource_manager.h"

bool rgl_container_handle_event_impl(rglContainer_widget *self, rglWindow_event e);

extern rglWidget_base *widget_create_text(rglContainer_widget *, rglString const &, rglString const &,
                                          float const &, float const &, float const &);

// WBRE_WIP _ZN21rglCombo_label_widget15create_controlsEv: fully reconstructed (same order, same virtual slots via the set_mesh slot cast, same temporaries; ours 1002B vs 1018B, only register allocation/scheduling and cold-block layout differ) but Unicorn EQUIV cannot verify it: every fuzz seed faults on the first `this->size` load, so the target only ever covers 1/16 blocks
void rglCombo_label_widget::create_controls()
{
    m_left =
        create_combo_label_button(this, true, 0.0f, 0.0f, rglVec2{1.1f * size.x * 0.04f, 0.04f * size.y});
    m_right = create_combo_label_button(this, false, 7.1f * size.x * 0.04f, 0.0f,
                                        rglVec2{1.1f * size.x * 0.04f, 0.04f * size.y});
    m_label =
        widget_create_text(this, rglString(""), rglString(""), 1.1f * size.x * 0.04f, 0.0f, 0.02f * size.y);
    m_label->set_text_flags(0x10);
    m_label->set_size(rglVec2{6.0f * size.x * 0.04f, 0.04f * size.y});
    // Slot cast keeps the call a plain indirect one: the header's inline
    // set_mesh body would otherwise be devirtualised into this TU.
    typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
    void **vtable = *reinterpret_cast<void ***>(m_label);
    set_mesh_fn set_mesh = reinterpret_cast<set_mesh_fn>(vtable[0x120 / sizeof(void *)]);
    set_mesh(m_label, RGL_WIDGET_MESH_4, rgl_rm.get_mesh(rglString("cb_ui_title_panel"))->create_copy());
    m_label->set_text_position(rglVec2{0.472f * size.x * 0.04f, 0.35f * size.y * 0.04f});
    m_label->set_size(rglVec2{5.528f * size.x * 0.04f, 0.707f * size.y * 0.04f});
}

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
