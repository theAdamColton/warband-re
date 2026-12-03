// rglListbox: a listbox UI widget.

#ifndef WBRE_RGL_LISTBOX_H
#define WBRE_RGL_LISTBOX_H

#include <utility>

#include "rgl_container_widget.h"

class rglMesh;

class rglListbox : public rglContainer_widget
{
  public:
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

    virtual bool handle_event(rglWindow_event e);
    virtual void set_value_i(int v);
    virtual void add_item(const rglString &text)
    {
        int count = rgl_get_num_chars(text);
        float size = 0.02f;
        float width = (float)count * 0.02f * 0.39f;
        if (width > 0.21f)
            size = (0.21f / width) * 0.02f;
        if (m_font_size > size)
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

  private:
    char pad_3c8[0x3d8 - 0x3c8];
    std::vector<rglString> items; // 0x3d8
    rglMesh *child_meshes[13];    // 0x3f0
    char pad_458[0x45c - 0x458];
    bool child_meshes_valid; // 0x45c
};

#endif
