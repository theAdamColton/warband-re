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
    // WBRE_EQUIV _ZN15rglCombo_button9clear_allEv: same scan/erase/delete of rgl_window_manager.m_popups
    // and the same rglPopup delete (vtable[8] compare against rglPopup::~rglPopup then base dtor +
    // operator delete); only codegen differs: our GCC inlines rglContainer_widget's destructor into the
    // delete path instead of leaving the out-of-line call the target keeps, and the scan loop keeps
    // rdi/popups[0] in registers (inlining / register allocation only).
    virtual void clear_all()
    {
        if (popup != 0)
        {
            std::vector<rglPopup *> &popups = rgl_window_manager.m_popups;
            std::size_t count = popups.size();
            for (std::size_t i = 0; i < count; ++i)
                if (popups[i] == popup)
                {
                    popups.erase(popups.begin() + i);
                    delete popup;
                    break;
                }
        }
        popup = 0;
    }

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

    virtual ~rglCombo_button();

  private:
    bool is_open; // 0x318
    char pad_319[7];
    rglPopup *popup;              // 0x320
    std::vector<rglString> items; // 0x328
    rglMesh *child_meshes[13];    // 0x340
};

// Out-of-line inline definition of rglCombo_button's destructor: detach the popup from
// rgl_window_manager.m_popups and delete it, then the items vector is destroyed.
// WBRE_EQUIV _ZN15rglCombo_buttonD1Ev: same body (scan rgl_window_manager.m_popups for popup, erase and
// delete it, popup = 0, then the items vector); only codegen differs: our GCC inlines
// rglContainer_widget's destructor into the delete path instead of keeping the out-of-line call and the
// vtable store relocates to our own weak vtable copy (register allocation / inlining only).
// WBRE_EQUIV _ZN15rglCombo_buttonD2Ev: same function as D1Ev (alias at the same address), same reason.
// WBRE_EQUIV _ZN15rglCombo_buttonD0Ev: deleting destructor; same body as D1Ev followed by the base
// destructor and operator delete, same inlining/vtable-relocation difference as above.
inline rglCombo_button::~rglCombo_button()
{
    if (popup != 0)
    {
        std::vector<rglPopup *> &popups = rgl_window_manager.m_popups;
        std::size_t count = popups.size();
        for (std::size_t i = 0; i < count; ++i)
            if (popups[i] == popup)
            {
                popups.erase(popups.begin() + i);
                delete popup;
                break;
            }
    }
    popup = 0;
}

#endif
