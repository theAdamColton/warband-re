// rglScene_widget: a widget that owns an rglRender_context.

#ifndef WBRE_RGL_SCENE_WIDGET_H
#define WBRE_RGL_SCENE_WIDGET_H

#include <cmath>

#include "../../include/rgl_math.h"
#include "../../include/rgl_window_manager.h"
#include "rgl_render_context.h"
#include "rgl_scene.h"
#include "rgl_widget.h"

static inline int rgl_round_half_down(float f)
{
    float floored = floorf(f);
    int i = (int)floored;
    if (!(f - floored <= 0.5f))
        i++;
    return i;
}

class rglScene_widget : public rglWidget_base
{
  public:
    rglScene_widget() : rglWidget_base(no_init())
    {
        m_context.m_at_0x1ea = 1;
        position.x = 0;
        position.y = 0;
        layout_size.x = 1.0f;
        layout_size.y = 0.75f;
        m_context.m_at_0x21c = 0x200;
        m_context.m_at_0x60 = 1;
        m_at_0x640 = false;
    }

    virtual ~rglScene_widget() {}
    virtual void tick(float dt) {}

    // WBRE_EQUIV _ZN15rglScene_widget6renderEP17rglRender_contextRfRK7rglVec2S5_: same viewport rounding, light/mesh setup and scene render; only the height/layout_size xmm4/xmm5 allocation and a hoisted lea of &m_context differ
    virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b)
    {
        if (m_at_0x640)
        {
            m_at_0x640 = false;
            return;
        }
        float width = (float)rgl_window_manager.m_c38;
        m_context.m_viewport_x = rgl_round_half_down(width * position.x);
        float height = (float)rgl_window_manager.m_client_height;
        float inv = 1.0f / rgl_window_manager.m_c00;
        m_context.m_viewport_y =
            rgl_round_half_down((rgl_window_manager.m_c00 - (layout_size.y + position.y)) * height * inv);
        m_context.m_viewport_w = rgl_round_half_down(width * layout_size.x);
        float sh = layout_size.y * height * inv;
        float fsh = floorf(sh);
        m_context.m_at_0x98 = rgl_window_manager.m_client_height;
        m_context.m_at_0x90 = 0;
        m_context.m_at_0x94 = 1.0f;
        m_context.mark_scene_render();
        int ih = (int)fsh;
        if (!(sh - fsh <= 0.5f))
            ih++;
        m_context.m_viewport_h = ih;
        m_context.set_mesh_list(m_scene->mesh_list());
        m_context.assign_lights(m_scene->lights());
        m_scene->render(&m_context, true);
        time += 1.0f;
        rglWidget_base::render(ctx, time, a, b);
    }

    // WBRE_EQUIV _ZN15rglScene_widget29get_screen_pos_from_world_posERK7rglVec3: same projection math; only xmm register allocation and instruction scheduling differ
    rglVec2 get_screen_pos_from_world_pos(const rglVec3 &world)
    {
        const rglRender_context &c = m_context;
        float py = world.y - c.m_camera_pos.y;
        float px = world.x - c.m_camera_pos.x;
        float pz = world.z - c.m_camera_pos.z;
        float f = c.m_proj.rot_f.y * py + c.m_proj.rot_f.x * px;
        f += c.m_proj.rot_f.z * pz;
        float s = c.m_proj.rot_s.y * py + c.m_proj.rot_s.x * px;
        s += c.m_proj.rot_s.z * pz;
        if (c.m_perspective)
        {
            float w = c.m_proj.rot_u.y * py + c.m_proj.rot_u.x * px;
            w += c.m_proj.rot_u.z * pz;
            if (!(w > 0.0f))
            {
                f = (f * -c.m_1d0) / w;
                s = (s * -c.m_1d0) / w;
            }
            else
            {
                f = -1.0f;
                s = -1.0f;
            }
        }
        rglVec2 r;
        r.x = ((s - c.m_viewport[0]) * layout_size.x) / (c.m_viewport[1] - c.m_viewport[0]) + position.x;
        r.y = ((f - c.m_viewport[3]) * layout_size.y) / (c.m_viewport[2] - c.m_viewport[3]) + position.y;
        return r;
    }

    // WBRE_EQUIV _ZN15rglScene_widget15translate_mouseER7rglVec3S1_: same projection/unprojection math
    void translate_mouse(rglVec3 &near_out, rglVec3 &far_out)
    {
        const rglRender_context &c = m_context;
        float sy = ((rgl_window_manager.m_mouse_pos.y - position.y) / layout_size.y) *
                       (c.m_viewport[2] - c.m_viewport[3]) +
                   c.m_viewport[3];
        float sx = ((rgl_window_manager.m_mouse_pos.x - position.x) / layout_size.x) *
                       (c.m_viewport[1] - c.m_viewport[0]) +
                   c.m_viewport[0];
        float nd = -c.m_1d0;
        float fx;
        float fy;
        if (c.m_perspective)
        {
            fx = (sx * c.m_1d4) / c.m_1d0;
            fy = (sy * c.m_1d4) / c.m_1d0;
        }
        rglVec3 near = c.m_proj.rot_s * sx + c.m_proj.rot_f * sy + c.m_proj.rot_u * nd + c.m_camera_pos;
        near_out = near;
        float fd = -c.m_1d4;
        rglVec3 far = c.m_proj.rot_s * fx + c.m_proj.rot_f * fy + c.m_proj.rot_u * fd + c.m_camera_pos;
        far_out = far;
    }

  private:
    char pad_314[0x318 - 0x314];
    rglScene *m_scene;           // 0x318
  public:                        // Map_window::set_context_menu reads the render context directly
    rglRender_context m_context; // 0x320
  private:
    bool m_at_0x640; // 0x640
};

#endif
