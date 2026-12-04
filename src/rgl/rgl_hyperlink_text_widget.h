// rglHyperlink_text_widget: a text widget with clickable hyperlink regions.

#ifndef WBRE_RGL_HYPERLINK_TEXT_WIDGET_H
#define WBRE_RGL_HYPERLINK_TEXT_WIDGET_H

#include <vector>

#include "../../include/rgl_math.h"
#include "../../include/rgl_window_manager.h"
#include "rgl_check_box_widget.h"
#include "rgl_resource_manager.h"
#include "rgl_widget.h"

class rglHyperlink_text_widget : public rglWidget_base
{
  public:
    virtual ~rglHyperlink_text_widget()
    {
        if (m_378)
            delete m_378;
        if (m_360)
            delete m_360;
        if (m_348)
            delete m_348;
        if (m_330)
            delete m_330;
        if (m_318)
            delete m_318;
    }

    // WBRE_EQUIV _ZN24rglHyperlink_text_widget12handle_eventE15rglWindow_event: same hit-test/click logic; the singleton fields are reached through the GOT (extern default-visibility object) instead of the target's direct rip-relative accesses, which also changes register allocation (r12 holds the GOT base rather than the result)
    virtual bool handle_event(rglWindow_event e)
    {
        bool result = false;
        if ((e & 7) != 0)
        {
            float mouse_x = rgl_window_manager.m_mouse_pos.x;
            float mouse_y = rgl_window_manager.m_mouse_pos.y;
            if (rgl_window_manager.m_4ea0 && (rgl_window_manager.m_4ea1 || rgl_window_manager.m_feb8 <= 0.5f))
            {
                float ratio = (float)rgl_window_manager.m_c38 /
                              ((float)rgl_window_manager.m_client_height / rgl_window_manager.m_c00);
                if (ratio < 1.0f)
                    ratio = 1.0f;
                mouse_x = (mouse_x - 0.5f) * ratio + 0.5f;
            }

            int old = m_390;
            m_390 = -1;
            long count = (long)(m_380 - m_378);
            for (long i = 0; i != count; i++)
            {
                if (m_318[i].x + position.x <= mouse_x && mouse_x < m_330[i].x + position.x &&
                    m_318[i].y + position.y <= mouse_y && mouse_y < m_330[i].y + position.y)
                {
                    m_390 = m_378[i];
                    break;
                }
            }
            if (old != m_390)
                update_text();
        }
        else if ((e & 8) != 0)
        {
            float mouse_x = rgl_window_manager.m_mouse_pos.x;
            float mouse_y = rgl_window_manager.m_mouse_pos.y;
            if (rgl_window_manager.m_4ea0 && (rgl_window_manager.m_4ea1 || rgl_window_manager.m_feb8 <= 0.5f))
            {
                float ratio = (float)rgl_window_manager.m_c38 /
                              ((float)rgl_window_manager.m_client_height / rgl_window_manager.m_c00);
                if (ratio < 1.0f)
                    ratio = 1.0f;
                mouse_x = (mouse_x - 0.5f) * ratio + 0.5f;
            }

            long count = (long)(m_380 - m_378);
            for (long i = 0; i != count; i++)
            {
                if (m_318[i].x + position.x <= mouse_x && mouse_x < m_330[i].x + position.x &&
                    m_318[i].y + position.y <= mouse_y && mouse_y < m_330[i].y + position.y)
                {
                    add_event((rglWindow_event)0x10000);
                    rgl_window_manager.play_click_sound();
                    m_394 = i;
                    break;
                }
            }
            result = true;
        }
        if (rglWidget_base::handle_event(e))
            result = true;
        return result;
    }

    virtual rglVec2 update_text()
    {
        if (!meshes[6])
        {
            rglMesh *mesh = new rglMesh();
            mesh->material = rgl_rm.get_ui_font_material();
            typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
            void **vtable = *reinterpret_cast<void ***>(this);
            set_mesh_fn set_mesh = reinterpret_cast<set_mesh_fn>(vtable[0x120 / sizeof(void *)]);
            set_mesh(this, (rglWidget_mesh_kind)6, mesh);
        }
        rglVec2 result;
        if (m_font)
        {
            meshes[6]->clear();
            result =
                m_font->add_hypertext(text, text_position.y, text_size, *meshes[6], 0xff000000, 0xff0000ff,
                                      0xffff0000, text_position.x, layout_size.x, (unsigned int)f_2dc, m_390,
                                      *reinterpret_cast<std::vector<rglVec3> *>(&m_318),
                                      *reinterpret_cast<std::vector<rglVec3> *>(&m_330),
                                      *reinterpret_cast<std::vector<int> *>(&m_378),
                                      *reinterpret_cast<std::vector<rglHyperlink_value_types> *>(&m_348),
                                      *reinterpret_cast<std::vector<int> *>(&m_360));
        }
        else
        {
            meshes[6]->clear();
            result = rgl_default_font->add_hypertext(
                text, text_position.y, text_size, *meshes[6], 0xff000000, 0xff0000ff, 0xffff0000,
                text_position.x, layout_size.x, (unsigned int)f_2dc, m_390,
                *reinterpret_cast<std::vector<rglVec3> *>(&m_318),
                *reinterpret_cast<std::vector<rglVec3> *>(&m_330),
                *reinterpret_cast<std::vector<int> *>(&m_378),
                *reinterpret_cast<std::vector<rglHyperlink_value_types> *>(&m_348),
                *reinterpret_cast<std::vector<int> *>(&m_360));
        }
        set_text_color(0xffffffff);
        return result;
    }

  private:
    char pad_314[0x318 - 0x314];
    rglVec3 *m_318;
    char pad_320[0x330 - 0x320];
    rglVec3 *m_330;
    char pad_338[0x348 - 0x338];
    void *m_348;
    char pad_350[0x360 - 0x350];
    void *m_360;
    char pad_368[0x378 - 0x368];
    int *m_378;
    int *m_380;
    char pad_388[0x390 - 0x388];
    int m_390;
    int m_394;
};

#endif
