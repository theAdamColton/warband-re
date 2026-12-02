// rglListbox: a listbox UI widget.

#ifndef WBRE_RGL_LISTBOX_H
#define WBRE_RGL_LISTBOX_H

#include "rgl_widget.h"

class rglMesh;

enum rglWidget_mesh_kind
{
    RGL_WIDGET_MESH_0 = 0
};

class rglListbox : public rglWidget_base
{
  public:
    virtual void tick(float dt);
    virtual int get_type()
    {
        return 0xc;
    }
    virtual void set_child_mesh(rglWidget_mesh_kind kind, rglMesh *mesh)
    {
        child_meshes[kind] = mesh;
        child_meshes_valid = false;
    }

  private:
    char pad_308[0x3f0 - 0x308];
    rglMesh *child_meshes[13]; // 0x3f0
    char pad_458[0x45c - 0x458];
    bool child_meshes_valid; // 0x45c
};

#endif
