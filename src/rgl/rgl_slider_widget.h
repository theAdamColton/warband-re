// rglSlider_widget and rglFill_slider_widget: slider UI widgets.

#ifndef WBRE_RGL_SLIDER_WIDGET_H
#define WBRE_RGL_SLIDER_WIDGET_H

#include "rgl_widget.h"

#include "../../include/rgl_window_manager.h"

class rglSlider_widget : public rglWidget_base
{
  public:
    virtual int get_type()
    {
        return 2;
    }

    ~rglSlider_widget()
    {
        if (__builtin_expect(f_31c == 1, 0))
        {
            rgl_window_manager.m_18 = nullptr;
            f_31c = 0;
            reinterpret_cast<unsigned int *>(this)[54] |= 0x10000;
            reinterpret_cast<int *>(this)[55] |= 0x10000;
        }
    }

  protected:
    int f_314;   // 0x314
    float f_318; // 0x318
    int f_31c;   // 0x31c focus flag (1 = has focus)
    float f_320; // 0x320
};

class rglFill_slider_widget : public rglSlider_widget
{
  public:
    virtual int get_type()
    {
        return 3;
    }

    virtual void update_handle()
    {
        if (meshes[3] && f_334 == value_f)
            return;
        if (meshes[3])
            delete meshes[3];
        if (m_handle_mesh)
        {
            meshes[3] = m_handle_mesh->create_copy();
            float sf[4];
            *(rglVec3 *)sf = m_scale;
            unsigned int axis = f_314;
            float inv = 1.0f / layout_size.x;
            float t = (value_f - f_308) / (f_30c - f_308);
            sf[axis] *= f_318 * inv + t * (1.0f - 2.0f * inv * f_318);
            meshes[3]->scale_vertices(*(rglVec3 *)sf, false, 1.0f);
            meshes[3]->color = (meshes[3]->color & 0xffffff) | f_348;
            f_318 = 0.008f * m_scale.x * 0.642f * 4.0f;
        }
        f_334 = value_f;
    }

    virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b)
    {
        mesh_flags[4] = true;
        mesh_flags[3] = true;
        mesh_flags[0] = true;
        update_handle();
        if (meshes[4])
        {
            float t = (value_f - f_308) / (f_30c - f_308);
            unsigned int axis = (unsigned int)f_314;
            meshes[4]->f_278.o.v[axis] = f_318 + t * (layout_size.v[axis] - 2.0f * f_318);
        }
        rglWidget_base::render(ctx, time, a, b);
    }

  private:
    char pad_324[0x328 - 0x324];
    rglMesh *m_handle_mesh; // 0x328
    char pad_330[0x334 - 0x330];
    float f_334;        // 0x334
    rglVec3 m_scale;    // 0x338
    unsigned int f_348; // 0x348
};

#endif
