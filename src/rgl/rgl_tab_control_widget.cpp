// rglTab_control_widget: out-of-line members.

#include "rgl_tab_control_widget.h"

#include "rgl_ini_file.h"
#include "rgl_mesh_copy.h"

extern rglIni_file game_variables_ini;

// The vtable-slot cast mirrors the target's codegen: it loads the set_size
// slot once at the top of each resize block (before the ini reads) and keeps
// the call a plain indirect one, instead of GCC sinking the vtable load down
// to the call site (which changes when a wild vtable pointer faults).
typedef void (*rgl_tab_set_size_fn)(rglWidget_base *, const rglVec2 &);

// Resizes the widget back to the "off" tab item: tab_item_size_x/y from
// game_variables_ini, the ui_*_op_off mesh selected by f_318, then the
// tab_item_mouse_event_size_x/y sizes.
static void rgl_tab_control_resize_off(rglTab_control_widget *self)
{
    void **vtable = *reinterpret_cast<void ***>(self);
    rgl_tab_set_size_fn set_size = reinterpret_cast<rgl_tab_set_size_fn>(vtable[0xf0 / sizeof(void *)]);
    self->f_31c = 1;
    {
        rglString key_y("tab_item_size_y");
        float sy = game_variables_ini.get_float_value_with_key(key_y);
        rglString key_x("tab_item_size_x");
        float sx = game_variables_ini.get_float_value_with_key(key_x);
        rglVec2 v{sx, sy};
        set_size(self, v);
    }
    if (self->f_318 == 13)
        self->set_mesh(RGL_WIDGET_MESH_0, rgl_rm.get_mesh(rglString("ui_general_op_off"))->create_copy());
    if (self->f_318 == 14)
        self->set_mesh(RGL_WIDGET_MESH_0, rgl_rm.get_mesh(rglString("ui_video_op_off"))->create_copy());
    if (self->f_318 == 15)
        self->set_mesh(RGL_WIDGET_MESH_0, rgl_rm.get_mesh(rglString("ui_control_off"))->create_copy());
    {
        rglString key_y("tab_item_mouse_event_size_y");
        float sy = game_variables_ini.get_float_value_with_key(key_y);
        rglString key_x("tab_item_mouse_event_size_x");
        float sx = game_variables_ini.get_float_value_with_key(key_x);
        rglVec2 v{sx, sy};
        set_size(self, v);
    }
}

// WBRE_EQUIV _ZN21rglTab_control_widget12handle_eventE15rglWindow_event: same event dispatch, both
// threshold checks against game_variables_ini "tab_item_mouse_offset_y1", the tab_item_size /
// tab_item_mouse_event_size reads, the f_318 ui_*_op_hl/off mesh chains and f_31c state updates;
// the set_size vtable-slot casts pin the slot loads where the target puts them, but GCC still
// inlines the weak inline rglMesh::create_copy at the mesh-swap sites instead of emitting the
// target's out-of-line calls (bigger frame, reordered hot/cold blocks).
bool rglTab_control_widget::handle_event(rglWindow_event e)
{
    if (e == (rglWindow_event)4 || (e == (rglWindow_event)1 && f_31c != 1))
    {
        if (f_31c == 2)
        {
            if (e == (rglWindow_event)1)
            {
                rglString key("tab_item_mouse_offset_y1");
                float y1 = game_variables_ini.get_float_value_with_key(key);
                // !(mouse.y < y1) matches the target's ucomiss+jbe: unordered (NaN) also returns.
                if (!(rgl_window_manager.m_mouse_pos.y < y1))
                    return true;
            }
            rgl_tab_control_resize_off(this);
        }
        return true;
    }
    if (e == (rglWindow_event)1 || e == (rglWindow_event)2)
    {
        if (f_31c == 1)
        {
            if (e == (rglWindow_event)1)
            {
                rglString key("tab_item_mouse_offset_y1");
                float y1 = game_variables_ini.get_float_value_with_key(key);
                // !(y1 < mouse.y) matches the target's ucomiss+jbe: unordered (NaN) also returns.
                if (!(y1 < rgl_window_manager.m_mouse_pos.y))
                    return true;
            }
            void **vtable = *reinterpret_cast<void ***>(this);
            rgl_tab_set_size_fn set_size =
                reinterpret_cast<rgl_tab_set_size_fn>(vtable[0xf0 / sizeof(void *)]);
            f_31c = 2;
            {
                rglString key_y("tab_item_size_y");
                float sy = game_variables_ini.get_float_value_with_key(key_y);
                rglString key_x("tab_item_size_x");
                float sx = game_variables_ini.get_float_value_with_key(key_x);
                rglVec2 v{sx, sy};
                set_size(this, v);
            }
            if (f_318 == 13)
                set_mesh(RGL_WIDGET_MESH_0, rgl_rm.get_mesh(rglString("ui_general_op_hl"))->create_copy());
            if (f_318 == 14)
                set_mesh(RGL_WIDGET_MESH_0, rgl_rm.get_mesh(rglString("ui_video_op_hl"))->create_copy());
            if (f_318 == 15)
                set_mesh(RGL_WIDGET_MESH_0, rgl_rm.get_mesh(rglString("ui_control_hl"))->create_copy());
            {
                rglString key_y("tab_item_mouse_event_size_y");
                float sy = game_variables_ini.get_float_value_with_key(key_y);
                rglString key_x("tab_item_mouse_event_size_x");
                float sx = game_variables_ini.get_float_value_with_key(key_x);
                rglVec2 v{sx, sy};
                set_size(this, v);
            }
            return true;
        }
        return e == (rglWindow_event)2;
    }
    return false;
}