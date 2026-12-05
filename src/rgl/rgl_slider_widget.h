// rglSlider_widget and rglFill_slider_widget: slider UI widgets.

#ifndef WBRE_RGL_SLIDER_WIDGET_H
#define WBRE_RGL_SLIDER_WIDGET_H

#include "rgl_widget.h"

#include "../../include/rgl_window_manager.h"

class rglSlider_widget : public rglWidget_base
{
  public:
    rglSlider_widget()
    {
        f_314 = 0;
        f_318 = 0.008f;
        value_f = 1.0f;
        f_31c = 0;
        f_320 = 0;
    }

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

    // WBRE_EQUIV _ZN16rglSlider_widget14focus_releasedEv: instruction scheduling only (vptr load hoisted before the global store); semantics identical
    void focus_released() override
    {
        rgl_window_manager.m_18 = nullptr;
        f_31c = 0;
        add_event((rglWindow_event)0x10000);
    }

    // WBRE_EQUIV _ZN16rglSlider_widget14focus_obtainedEv: identical focus handoff, aspect-ratio mouse remap and drag-offset math; only instruction scheduling of the final handle computation differs
    void focus_obtained() override
    {
        if (rgl_window_manager.m_18)
        {
            if (rgl_window_manager.m_18 == this)
                return;
            rgl_window_manager.m_18->focus_released();
        }
        if (rgl_window_manager.m_18 == this)
            return;
        unsigned int axis = f_314;
        float mouse = rgl_window_manager.m_mouse_pos.v[axis];
        if (axis == 0 && rgl_window_manager.m_4ea0 &&
            (rgl_window_manager.m_4ea1 || rgl_window_manager.m_feb8 <= 0.5f))
        {
            float ratio = (float)rgl_window_manager.m_c38 /
                          ((float)rgl_window_manager.m_client_height / rgl_window_manager.m_c00);
            if (ratio < 1.0f)
                ratio = 1.0f;
            mouse = (mouse - 0.5f) * ratio + 0.5f;
        }
        f_31c = 1;
        rgl_window_manager.m_18 = this;
        f_320 = mouse - (f_318 + (value_f - f_308) / (f_30c - f_308) * (layout_size.v[axis] - 2.0f * f_318) +
                         position.v[axis]);
    }

    // WBRE_EQUIV _ZN16rglSlider_widget12handle_eventE15rglWindow_event: same hit-test/drag/clamp logic; singleton fields are reached through GOT/relocated RIP accesses instead of the target's direct absolute disp32, which also changes register allocation and clamp branch layout
    virtual bool handle_event(rglWindow_event e)
    {
        bool result = false;
        if (f_31c == 0)
        {
            if (e == 0x10)
            {
                rgl_window_manager.play_click_sound();
                unsigned int axis = f_314;
                float mouse = rgl_window_manager.m_mouse_pos.v[axis];
                if (axis == 0 && rgl_window_manager.m_4ea0 &&
                    (rgl_window_manager.m_4ea1 || rgl_window_manager.m_feb8 <= 0.5f))
                {
                    float ratio = (float)rgl_window_manager.m_c38 /
                                  ((float)rgl_window_manager.m_client_height / rgl_window_manager.m_c00);
                    if (ratio < 1.0f)
                        ratio = 1.0f;
                    mouse = (mouse - 0.5f) * ratio + 0.5f;
                }
                float handle = (value_f - f_308) / (f_30c - f_308) * (layout_size.v[axis] - 2.0f * f_318) +
                               f_318 + position.v[axis];
                float threshold = 0.01f + f_318;
                if (handle - threshold < mouse && mouse < handle + threshold)
                {
                    focus_obtained();
                    result = true;
                }
                else
                {
                    f_320 = 0;
                    float t = (mouse - position.v[axis] - f_318) / (layout_size.v[axis] - 2.0f * f_318);
                    float value = f_308 + t * (f_30c - f_308);
                    if (f_308 > value)
                        value_f = f_308;
                    else
                        value_f = f_30c < value ? f_30c : value;
                    add_event((rglWindow_event)0x10000);
                    result = true;
                }
            }
        }
        else if (e == 8)
        {
            focus_released();
            result = true;
        }
        else
        {
            unsigned int axis = f_314;
            float mouse = rgl_window_manager.m_mouse_pos.v[axis];
            if (axis == 0 && rgl_window_manager.m_4ea0 &&
                (rgl_window_manager.m_4ea1 || rgl_window_manager.m_feb8 <= 0.5f))
            {
                float ratio = (float)rgl_window_manager.m_c38 /
                              ((float)rgl_window_manager.m_client_height / rgl_window_manager.m_c00);
                if (ratio < 1.0f)
                    ratio = 1.0f;
                mouse = (mouse - 0.5f) * ratio + 0.5f;
            }
            mouse -= f_320;
            float t = (mouse - position.v[axis] - f_318) / (layout_size.v[axis] - 2.0f * f_318);
            float value = f_308 + t * (f_30c - f_308);
            if (f_308 > value)
                value_f = f_308;
            else
                value_f = f_30c < value ? f_30c : value;
            add_event((rglWindow_event)0x10000);
        }
        if (rglWidget_base::handle_event(e))
            result = true;
        return result;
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
    rglFill_slider_widget()
    {
        f_330 = true;
        m_scale.x = 1.0f;
        m_scale.y = 1.0f;
        m_scale.z = 1.0f;
        f_348 = 0xff000000;
        m_handle_mesh = 0;
        f_334 = 1.0f;
    }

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
    bool f_330;             // 0x330
    char pad_331[3];        // 0x331
    float f_334;            // 0x334
    rglVec3 m_scale;        // 0x338
    unsigned int f_348;     // 0x348
};

#endif
