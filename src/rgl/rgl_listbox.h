// rglListbox: a listbox UI widget.

#ifndef WBRE_RGL_LISTBOX_H
#define WBRE_RGL_LISTBOX_H

#include <algorithm>
#include <utility>

#include "rgl_container_widget.h"
#include "../../include/rgl_window_manager.h"

class rglMesh;

class rglListbox : public rglContainer_widget
{
  public:
    rglListbox(const rglString &name) : rglContainer_widget(name)
    {
        f_3cc = false;
        f_300 = 0;
        f_2fc = 0;
        button_size_x = 0.2265f;
        button_size_y = 0.029f;
        button_pos_x = 0.0135f;
        button_text_size_x = 0.018f;
        button_text_size_y = 0.018f;
        button_text_pos_x = 0.02f;
        button_text_pos_y = 0.01f;
        child_meshes_valid = false;
        for (int i = 0; i < 10; i++)
            child_meshes[i] = 0;
    }

    virtual ~rglListbox() {}
    virtual int get_type()
    {
        return 0xc;
    }
    virtual void tick(float dt)
    {
        tick_tooltip();
    }
    virtual void set_child_mesh(rglWidget_mesh_kind kind, rglMesh *mesh)
    {
        child_meshes[kind] = mesh;
        child_meshes_valid = false;
    }

    // WBRE_EQUIV _ZN10rglListbox12handle_eventE15rglWindow_event: same logic; GCC schedules the reverse
    // scan differently (reloads the children begin pointer at the loop head instead of retaining it on
    // the flags-skipped path) and picks different callee-saved registers for this/index.
    virtual bool handle_event(rglWindow_event e)
    {
        if (e != (rglWindow_event)8)
        {
            for (int i = (int)m_children.size() - 1; i >= 0; i--)
            {
                if (m_children[i]->flags & 3)
                    continue;
                if (!is_over_widget(m_children[i], rgl_window_manager.m_mouse_pos))
                    continue;
                if (!m_children[i]->handle_event(e))
                    continue;
                value_i = i;
                add_event((rglWindow_event)0x10000);
                break;
            }
        }
        for (int i = 0; i < (int)m_children.size(); i++)
            m_children[i]->set_value_i(i == value_i ? 1 : 0);
        return true;
    }
    virtual void set_value_i(int v);
    virtual void add_item(const rglString &text)
    {
        int count = rgl_get_num_chars(text);
        float size = 0.02f;
        float width = (float)count * 0.02f * 0.39f;
        if (width > 0.21f)
            size = (0.21f / width) * 0.02f;
        if (text_size.x > size)
            set_text_size(rglVec2{size, size});
        items.emplace_back(std::move(const_cast<rglString &>(text)));
        f_300++;
        if (items.size() == 1)
            set_value_i(0);
        child_meshes_valid = false;
    }
    virtual void clear_items()
    {
        items.clear();
        f_300 = 0;
        value_i = 0;
        child_meshes_valid = false;
    }
    virtual void remove_item(const int &index);
    virtual void insert_item(const rglString &text, const int &index);

  private:
    bool f_3cc; // 0x3cc
    char pad_3cd[0x3d8 - 0x3cd];
    std::vector<rglString> items; // 0x3d8
    rglMesh *child_meshes[10];    // 0x3f0
    float button_size_x;          // 0x440
    float button_size_y;          // 0x444
    float button_pos_x;           // 0x448
    float button_text_size_x;     // 0x44c
    float button_text_size_y;     // 0x450
    float button_text_pos_x;      // 0x454
    float button_text_pos_y;      // 0x458
    bool child_meshes_valid;      // 0x45c
    char pad_45d[0x468 - 0x45d];
};

// WBRE_EQUIV _ZN10rglListbox11remove_itemERKi: same logic; GCC does not inline set_value_i here
// (the target had its definition earlier in the TU), so this remains an out-of-line virtual call.
// WBRE_WIP _ZN10rglListbox11insert_itemERK9rglStringRKi: body is complete (same text sizing, the same
// rglString::insert at cbegin()+index, f_300++ and set_value_i(0) for a single item) but cannot be
// compared: the target calls the symbol-less local helper at 0xebaa60 (rgl_get_num_chars) and our
// out-of-line rgl_get_num_chars call has no name in the target, so the harness cannot relocate it;
// additionally our GCC inlines vector<rglString>::insert here (called once in this TU) instead of the
// target's out-of-line call.
inline void rglListbox::insert_item(const rglString &text, const int &index)
{
    int count = rgl_get_num_chars(text);
    float size = 0.02f;
    float width = (float)count * 0.02f * 0.39f;
    if (width > 0.21f)
        size = (0.21f / width) * 0.02f;
    if (text_size.x > size)
        set_text_size(rglVec2{size, size});
    items.insert(items.cbegin() + index, text);
    f_300++;
    if (items.size() == 1)
        set_value_i(0);
    child_meshes_valid = false;
}

inline void rglListbox::remove_item(const int &index)
{
    items.erase(items.begin() + index);
    f_300--;
    set_value_i(std::max(value_i, f_300 - 1));
    child_meshes_valid = false;
}

#endif
