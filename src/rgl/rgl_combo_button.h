// rglCombo_button: a combo button widget with child mesh support.

#ifndef WBRE_RGL_COMBO_BUTTON_H
#define WBRE_RGL_COMBO_BUTTON_H

#include <vector>

#include "rgl_button.h"
#include "rgl_string.h"
#include "rgl_widget.h"

class rglMesh;

class rglCombo_button : public rglButton_base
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

    virtual inline void set_value_i(int v);

    virtual inline void add_item(const rglString &text);

    virtual void remove_item(int const &index);

    virtual void clear_items()
    {
        items.clear();
        f_300 = 0;
        value_i = 0;
    }

  private:
    bool is_open; // 0x318
    char pad_319[0x328 - 0x319];
    std::vector<rglString> items; // 0x328
    rglMesh *child_meshes[13];    // 0x340
};

#endif
