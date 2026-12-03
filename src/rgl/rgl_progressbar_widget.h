// rglProgressbar_widget: progress bar UI widget.

#ifndef WBRE_RGL_PROGRESSBAR_WIDGET_H
#define WBRE_RGL_PROGRESSBAR_WIDGET_H

#include "../../include/rgl_math.h"
#include "rgl_widget.h"

class rglProgressbar_widget : public rglWidget_base
{
  public:
    ~rglProgressbar_widget() {}

    virtual void update_handle()
    {
        if (meshes[4] && !m_dirty)
            return;
        if (meshes[4])
            delete meshes[4];
        if (m_handle_mesh)
        {
            meshes[4] = m_handle_mesh->create_copy();
            float sf[4];
            *(rglVec3 *)sf = m_scale;
            sf[m_handle_axis] *= value_f;
            meshes[4]->scale_vertices(*(rglVec3 *)sf, true, value_f);
            if (meshes[4]->f_2c4 != 1)
            {
                meshes[4]->f_2c4 = 1;
                meshes[4]->sorting_key_valid = false;
            }
            m_dirty = false;
        }
    }

    // WBRE_WIP _ZN21rglProgressbar_widget6renderEP17rglRender_contextRfRK7rglVec2S5_: vtable offset differs by 8B due to extra _vpad19 in rglWidget_base (removing it breaks other TUs)
    virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b)
    {
        mesh_flags[4] = true;
        mesh_flags[0] = true;
        update_handle();
        rglWidget_base::render(ctx, time, a, b);
    }

  private:
    unsigned int m_handle_axis; // 0x314
    char pad_318[0x320 - 0x318];
    rglMesh *m_handle_mesh; // 0x320
    bool m_dirty;           // 0x328
    char pad_329[0x32c - 0x329];
    rglVec3 m_scale; // 0x32c
};

#endif
