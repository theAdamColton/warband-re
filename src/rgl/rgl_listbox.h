// rglListbox: a listbox UI widget.

#ifndef WBRE_RGL_LISTBOX_H
#define WBRE_RGL_LISTBOX_H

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
