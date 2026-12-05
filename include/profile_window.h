// Reconstructed Profile_window: a game window with inline overrides
// for full_screen/deactivate and a single extra rglString member.

#ifndef WBRE_PROFILE_WINDOW_H
#define WBRE_PROFILE_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"
#include "tableau_manager_data.h"
#include "../src/rgl/rgl_widget.h"

class Profile_window : public Game_window
{
  public:
    virtual ~Profile_window() {}

    virtual void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    virtual bool full_screen()
    {
        return true;
    }

    // WBRE_EQUIV _ZN14Profile_window28adjust_character_image_ratioEP14rglWidget_baseRKib: identical guards, ratio expression, the skipped rescale and the shared translate; only block layout (rescale block inline vs the target's shared tail), xmm registers and stack slots differ
    void adjust_character_image_ratio(rglWidget_base *widget, int const &index, bool param_3)
    {
        if (!widget || index < 0)
            return;
        Tableau_manager_data *data = &tableau_manager.data[index];
        float a_x = data->mesh_a.x;
        if (a_x != 0.0f)
            return;
        float b_x = data->mesh_b.x;
        float a_y = data->mesh_a.y;
        float w = b_x - a_x;
        float h = data->mesh_b.y - a_y;
        float scale = 1.0f;
        float scaled_w = w;
        bool rescale = true;
        if (rgl_window_manager.m_4ea0 == 0 ||
            (rgl_window_manager.m_4ea1 == 0 && !(rgl_window_manager.m_feb8 <= 0.5f)))
        {
            float ratio = ((float)rgl_window_manager.m_c38 * w) /
                          ((float)rgl_window_manager.m_client_height * h * (w / h));
            if (ratio > 1.0f)
                scale = ratio * 0.75f;
            else
                rescale = false;
        }
        if (rescale)
        {
            scaled_w = w / scale;
            widget->meshes[0]->rescale_mesh_2d(rglVec2{0.0f, a_y}, rglVec2{scaled_w, h});
        }
        if (param_3)
        {
            rglTrueVec3 offset{b_x * 0.5f - scaled_w * 0.5f, 0.0f, 0.0f};
            widget->meshes[0]->translate_vertices(offset);
        }
    }

  private:
    char pad_150[0x60]; // 0x150
    rglString m_1b0;    // 0x1b0
};

#endif
