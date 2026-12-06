// rglSlider_widget and rglFill_slider_widget: slider UI widgets.

#ifndef WBRE_RGL_SLIDER_WIDGET_H
#define WBRE_RGL_SLIDER_WIDGET_H

#include "rgl_widget.h"

#include <cmath>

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

    // WBRE_WIP _ZN16rglSlider_widget4tickEf: fails fuzz --runs 1500 --seed 0x9e3779b97f4a7c15 (run #39): memory write differs at 0x3f000167: target=010000803f000080 vs ; was EQUIV: same size/alpha/position animation maths, the two mesh rescales, calculate_size_from_meshes + set_size(0.25*x, size_min.y) and the set_text_color calls; the target reaches the color setter through a runtime vtable-slot comparison against rglWidget_base::set_text_color (inlining the base store on the taken path) which no source-level call reproduces
    virtual void tick(float time)
    {
        (void)time;
        tick_tooltip();
        float t_alpha =
            (float)((long long)rgl_cur_msec[timer_28.type] - (long long)timer_28.start_msec) / 100000.0f;
        float t_size =
            (float)((long long)rgl_cur_msec[size_timer.type] - (long long)size_timer.start_msec) / 100000.0f;
        float t_pos =
            (float)((long long)rgl_cur_msec[position_timer.type] - (long long)position_timer.start_msec) /
            100000.0f;

        if (size_anim_duration > t_size)
        {
            float inv = 1.0f / size_anim_duration;
            float rest = size_anim_duration - t_size;
            float x = (size_anim_target.x * t_size + size_anim_source.x * rest) * inv;
            float y = (size_anim_target.y * t_size + size_anim_source.y * rest) * inv;
            rglVec3 v{x / size.x, y / size.y, 1.0f};
            meshes[0]->scale_vertices(v, false, 1.0f);
            rglVec3 v2{x / size.x, y / size.y, 1.0f};
            meshes[4]->scale_vertices(v2, false, 1.0f);
            calculate_size_from_meshes();
            set_size(rglVec2{x * 0.25f, layout_size.y});
            size.x = x;
            size.y = y;
        }
        else if (size_animating)
        {
            float x = size_anim_target.x / size.x;
            float y = size_anim_target.y / size.y;
            size_animating = false;
            rglVec3 v{x, y, 1.0f};
            meshes[0]->scale_vertices(v, false, 1.0f);
            rglVec3 v2{x, y, 1.0f};
            meshes[4]->scale_vertices(v2, false, 1.0f);
            calculate_size_from_meshes();
            set_size(rglVec2{size_anim_target.x * 0.25f, layout_size.y});
            size = size_anim_target;
        }

        if (f_7c > t_alpha)
        {
            float src_a = (float)(int)((unsigned int)alpha_anim_source >> 24);
            float dst_a = (float)(int)((unsigned int)alpha_anim_target >> 24);
            float a = (src_a * (f_7c - t_alpha) + dst_a * t_alpha) * (1.0f / f_7c);
            int whole = (int)floorf(a);
            int alpha = (!(a - (float)whole <= 0.5f)) ? whole + 1 : whole;
            unsigned int ab = (unsigned int)((unsigned int)alpha & 0xff);
            meshes[0]->color = (meshes[0]->color & 0x00ffffffu) | (ab << 24);
            meshes[4]->color = (meshes[4]->color & 0x00ffffffu) | (ab << 24);
            set_text_color((color & 0x00ffffffu) | (ab << 24));
        }
        else if (f_d1)
        {
            f_d1 = false;
            meshes[0]->color = (meshes[0]->color & 0x00ffffffu) | alpha_anim_target;
            meshes[4]->color = (meshes[4]->color & 0x00ffffffu) | alpha_anim_target;
            set_text_color((color & 0x00ffffffu) | alpha_anim_target);
        }

        if (position_anim_duration > t_pos)
        {
            float inv = 1.0f / position_anim_duration;
            float rest = position_anim_duration - t_pos;
            set_position(rglVec2{(position_anim_target.x * t_pos + position_anim_source.x * rest) * inv,
                                 (position_anim_target.y * t_pos + position_anim_source.y * rest) * inv});
        }
        else if (position_animating)
        {
            set_position(position_anim_target);
            position_animating = false;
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

    virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b)
    {
        mesh_flags[4] = true;
        mesh_flags[0] = true;
        if (meshes[4])
        {
            unsigned int axis = (unsigned int)f_314;
            meshes[4]->f_278.o.v[axis] =
                f_318 + (value_f - f_308) / (f_30c - f_308) * (layout_size.v[axis] - 2.0f * f_318);
        }
        rglWidget_base::render(ctx, time, a, b);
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

    // WBRE_EQUIV _ZN21rglFill_slider_widget4tickEf: identical size/alpha/position animation maths and the same mesh rescales, sentinel f_334 stores and set_text_color calls; the target reaches the color setter through a runtime vtable-slot comparison against rglWidget_base::set_text_color (speculative inline) and schedules the three timer loads differently, which no source-level call reproduces [demoted seed=0x219ff34db0c463ee: run #114 (eq1): written pages differ: target_only=['0x100000000'] ours_only=[]]
    virtual void tick(float time)
    {
        (void)time;
        tick_tooltip();
        float t_alpha =
            (float)((long long)rgl_cur_msec[timer_28.type] - (long long)timer_28.start_msec) / 100000.0f;
        float t_size =
            (float)((long long)rgl_cur_msec[size_timer.type] - (long long)size_timer.start_msec) / 100000.0f;
        float t_pos =
            (float)((long long)rgl_cur_msec[position_timer.type] - (long long)position_timer.start_msec) /
            100000.0f;

        if (size_anim_duration > t_size)
        {
            float inv = 1.0f / size_anim_duration;
            float rest = size_anim_duration - t_size;
            float x = size_anim_target.x * t_size + size_anim_source.x * rest;
            float y = size_anim_target.y * t_size + size_anim_source.y * rest;
            m_scale.z = 1.0f;
            f_334 = -23234124.0f;
            x *= inv;
            y *= inv;
            m_scale.y = y;
            m_scale.x = 0.25f * x / 0.642f;
            meshes[0]->scale_vertices(rglVec3{x / size.x, y / size.y, 1.0f}, false, 1.0f);
            meshes[4]->scale_vertices(rglVec3{x / size.x, y / size.y, 1.0f}, false, 1.0f);
            calculate_size_from_meshes();
            set_size(rglVec2{0.25f * x, layout_size.y});
            size.x = x;
            size.y = y;
        }
        else if (size_animating)
        {
            float x = size_anim_target.x / size.x;
            float y = size_anim_target.y / size.y;
            size_animating = false;
            m_scale.y = size_anim_target.y;
            f_334 = -23234124.0f;
            m_scale.x = 0.25f * size_anim_target.x / 0.642f;
            m_scale.z = 1.0f;
            meshes[0]->scale_vertices(rglVec3{x, y, 1.0f}, false, 1.0f);
            meshes[4]->scale_vertices(rglVec3{x, y, 1.0f}, false, 1.0f);
            calculate_size_from_meshes();
            set_size(rglVec2{0.25f * size_anim_target.x, layout_size.y});
            size = size_anim_target;
        }

        if (f_7c > t_alpha)
        {
            float src_a = (float)(int)(unsigned char)(alpha_anim_source >> 24);
            float dst_a = (float)(int)(unsigned char)(alpha_anim_target >> 24);
            float a = (src_a * (f_7c - t_alpha) + dst_a * t_alpha) * (1.0f / f_7c);
            float whole_f = floorf(a);
            int whole = (int)whole_f;
            f_334 = -23234124.0f;
            float frac = a - whole_f;
            int alpha = !(frac <= 0.5f) ? whole + 1 : whole;
            unsigned int ab = (unsigned int)alpha << 24;
            f_348 = ab;
            meshes[0]->color = (meshes[0]->color & 0xffffff) | ab;
            meshes[4]->color = (meshes[4]->color & 0xffffff) | ab;
            set_text_color((color & 0xffffff) | ab);
        }
        else if (f_d1)
        {
            f_d1 = false;
            f_334 = -23234124.0f;
            f_348 = alpha_anim_target;
            meshes[0]->color = (meshes[0]->color & 0xffffff) | alpha_anim_target;
            meshes[4]->color = (meshes[4]->color & 0xffffff) | alpha_anim_target;
            set_text_color((color & 0xffffff) | alpha_anim_target);
        }

        if (position_anim_duration > t_pos)
        {
            float inv = 1.0f / position_anim_duration;
            float rest = position_anim_duration - t_pos;
            set_position(rglVec2{(position_anim_target.x * t_pos + position_anim_source.x * rest) * inv,
                                 (position_anim_target.y * t_pos + position_anim_source.y * rest) * inv});
        }
        else if (position_animating)
        {
            set_position(position_anim_target);
            position_animating = false;
        }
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
