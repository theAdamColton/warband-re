// rglScene_widget: a widget that owns an rglRender_context.

#ifndef WBRE_RGL_SCENE_WIDGET_H
#define WBRE_RGL_SCENE_WIDGET_H

#include "../../include/rgl_math.h"
#include "rgl_render_context.h"
#include "rgl_widget.h"

class rglScene_widget : public rglWidget_base
{
  public:
    virtual ~rglScene_widget() {}
    virtual void tick(float dt) {}

    // WBRE_EQUIV _ZN15rglScene_widget29get_screen_pos_from_world_posERK7rglVec3: same transform math; only register allocation / expression scheduling and branch layout differ (e.g. addss destination and ucomiss operand order)
    rglVec2 get_screen_pos_from_world_pos(const rglVec3 &world)
    {
        const rglRender_context &c = m_context;
        rglVec3 p = world - c.m_camera_pos;
        float x = c.m_proj.rot_s.x * p.x + c.m_proj.rot_s.y * p.y + c.m_proj.rot_s.z * p.z;
        float y = c.m_proj.rot_f.x * p.x + c.m_proj.rot_f.y * p.y + c.m_proj.rot_f.z * p.z;
        if (c.m_perspective)
        {
            float w = c.m_proj.rot_u.x * p.x + c.m_proj.rot_u.y * p.y + c.m_proj.rot_u.z * p.z;
            if (w <= 0.0f)
            {
                x = (x * -c.m_1d0) / w;
                y = (y * -c.m_1d0) / w;
            }
            else
            {
                x = -1.0f;
                y = -1.0f;
            }
        }
        rglVec2 r;
        r.x = ((x - c.m_viewport[0]) * layout_size.x) / (c.m_viewport[1] - c.m_viewport[0]) + position.x;
        r.y = ((y - c.m_viewport[3]) * layout_size.y) / (c.m_viewport[2] - c.m_viewport[3]) + position.y;
        return r;
    }

  private:
    char pad_314[0x320 - 0x314];
    rglRender_context m_context; // 0x320
};

#endif
