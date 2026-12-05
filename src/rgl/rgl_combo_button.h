// rglCombo_button: a combo button widget with child mesh support.

#ifndef WBRE_RGL_COMBO_BUTTON_H
#define WBRE_RGL_COMBO_BUTTON_H

#include <algorithm>
#include <vector>

#include "../../include/rgl_window_manager.h"
#include "rgl_button.h"
#include "rgl_popup.h"
#include "rgl_string.h"
#include "rgl_widget.h"

class rglMesh;

class rglCombo_button : public rglButton_base
{
  public:
    // Overrides (replace base class vtable slots in place)
    virtual int get_type()
    {
        return 5;
    }

    virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b)
    {
        if (is_open)
        {
            state_314 = 0;
            mesh_flags[4] = false;
            mesh_flags[3] = true;
            mesh_flags[5] = false;
        }
        else
        {
            state_314 = 1;
            mesh_flags[4] = true;
            mesh_flags[5] = false;
            mesh_flags[3] = false;
        }
        rglWidget_base::render(ctx, time, a, b);
    }

    // WBRE_EQUIV _ZN15rglCombo_button12handle_eventE15rglWindow_event: unresolved relocations for create_menu_popup (13KB fn not yet reconstructed) prevent exact match; logic is complete
    virtual bool handle_event(rglWindow_event e)
    {
        bool result = false;
        if (e == (rglWindow_event)0x10)
        {
            result = true;
            if (items.size() != 0)
            {
                is_open = true;
                rgl_window_manager.play_click_sound();
                popup = create_menu_popup();
                popup->f_2f0 = this;
            }
        }
        else if (e == (rglWindow_event)0x10000)
        {
            is_open = false;
        }
        if (rglWidget_base::handle_event(e))
            result = true;
        return result;
    }

    virtual inline void set_value_i(int v);

    // New virtuals (appended to vtable in declaration order)
    virtual void clear_all();

    virtual void set_child_mesh(rglWidget_mesh_kind kind, rglMesh *mesh)
    {
        child_meshes[kind] = mesh;
    }

    virtual void clear_items()
    {
        items.clear();
        f_300 = 0;
        value_i = 0;
    }

    virtual void remove_item(int const &index);

    virtual void insert_item(const rglString &text, int const &value);

    virtual inline void add_item(const rglString &text);

    rglPopup *create_menu_popup();

  private:
    bool is_open; // 0x318
    char pad_319[7];
    rglPopup *popup;              // 0x320
    std::vector<rglString> items; // 0x328
    rglMesh *child_meshes[13];    // 0x340
};

#endif
