// rglCombo_button: a combo button widget with child mesh support.

#ifndef WBRE_RGL_COMBO_BUTTON_H
#define WBRE_RGL_COMBO_BUTTON_H

#include "rgl_listbox.h"
#include "rgl_widget.h"

class rglCombo_button : public rglWidget_base
{
  public:
    virtual int get_type()
    {
        return 5;
    }
    virtual void set_child_mesh(rglWidget_mesh_kind kind, rglMesh *mesh)
    {
        child_meshes[kind] = mesh;
    }

  private:
    char pad_308[0x340 - 0x308];
    rglMesh *child_meshes[13]; // 0x340
};

#endif
