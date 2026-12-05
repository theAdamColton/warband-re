// Reconstructed Graphics_options_window: inherits all data from Game_window.

#ifndef WBRE_GRAPHICS_OPTIONS_WINDOW_H
#define WBRE_GRAPHICS_OPTIONS_WINDOW_H

#include "game_window.h"
#include "language_manager.h"
#include "module_ini_options.h"
#include "rgl_window_manager.h"

#include "../src/rgl/rgl_gl_common.h"
#include "../src/rgl/rgl_snprintf.h"
#include "../src/rgl/rgl_widget.h"

extern Module_ini_options module_ini_options;
extern float rgl_pc_performance_ratio;
extern bool rgl_HDR_mode_selected;
extern bool rgl_DOF_mode_selected;

class Graphics_options_window : public Game_window
{
  public:
    virtual ~Graphics_options_window() {}

    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    void update_widgets(bool flag, _D3DFORMAT format, int a, int b);

    // WBRE_EQUIV _ZN23Graphics_options_window16auto_set_optionsEib10_D3DFORMAT: same branch/preset logic and field stores; GCC lays out the preset arms and uses a jump table differently
    void auto_set_options(int preset, bool flag, _D3DFORMAT format)
    {
        int cfg_20, cfg_24, cfg_38, cfg_40, cfg_44, cfg_8c, cfg_118, cfg_120;
        int cfg_124, cfg_128, cfg_12c, cfg_d8, cfg_134, cfg_a8;
        float cfg_94, cfg_98, cfg_130;
        int quality;
        int selected_hdr, selected_dof;

        if (preset == 2)
        {
            selected_hdr = 1;
            selected_dof = 0;
            cfg_20 = 1;
            cfg_24 = 1;
            cfg_38 = 0x32;
            cfg_8c = cfg_20;
            cfg_118 = cfg_20;
            cfg_120 = cfg_20;
            cfg_124 = 0;
            cfg_128 = 1;
            cfg_12c = 0;
            cfg_d8 = 1;
            cfg_94 = 0.0f;
            cfg_98 = 0.0f;
            cfg_130 = 100.0f;
            cfg_134 = 1;
            cfg_a8 = 0x46;
            quality = 3;
        }
        else if (preset < 3)
        {
            if (preset == 1)
            {
                selected_hdr = 0;
                selected_dof = 0;
                cfg_20 = 0;
                cfg_24 = 0;
                cfg_38 = 0;
                cfg_8c = cfg_20;
                cfg_118 = cfg_20;
                cfg_120 = cfg_20;
                cfg_124 = 0;
                cfg_128 = 0;
                cfg_12c = 0;
                cfg_d8 = 1;
                cfg_94 = 0.0f;
                cfg_98 = 0.0f;
                cfg_130 = 75.0f;
                cfg_134 = rgl_HLSL_mode == 0 ? 3 : 2;
                cfg_a8 = 0x1e;
                quality = 0;
            }
            else
            {
                rgl_HDR_mode_selected = rgl_config.m_at_0x128 != 0;
                rgl_DOF_mode_selected = rgl_config.m_at_0x124 != 0;
                update_widgets(flag, format, -1, -1);
                calculate_estimated_performance();
                return;
            }
        }
        else if (preset == 3)
        {
            selected_hdr = 1;
            selected_dof = 0;
            cfg_20 = 2;
            cfg_24 = 1;
            cfg_38 = 100;
            cfg_8c = cfg_20;
            cfg_118 = cfg_20;
            cfg_120 = cfg_20;
            cfg_124 = 0;
            cfg_128 = module_ini_options.m_at_0x1d8 == 0 ? 2 : 1;
            cfg_12c = 1;
            cfg_d8 = 0;
            cfg_94 = 1.0f;
            cfg_98 = 1.0f;
            cfg_130 = 125.0f;
            cfg_134 = 0;
            cfg_a8 = 100;
            quality = 5;
        }
        else if (preset == 4)
        {
            selected_hdr = 1;
            selected_dof = 1;
            cfg_20 = 2;
            cfg_24 = 1;
            cfg_38 = 100;
            cfg_8c = cfg_20;
            cfg_118 = cfg_20;
            cfg_120 = cfg_20;
            cfg_124 = 1;
            cfg_128 = module_ini_options.m_at_0x1d8 == 0 ? 2 : 1;
            cfg_12c = 1;
            cfg_d8 = 0;
            cfg_94 = 1.0f;
            cfg_98 = 1.0f;
            cfg_130 = 150.0f;
            cfg_134 = 0;
            cfg_a8 = 100;
            quality = 5;
        }
        else
        {
            rgl_HDR_mode_selected = rgl_config.m_at_0x128 != 0;
            rgl_DOF_mode_selected = rgl_config.m_at_0x124 != 0;
            update_widgets(flag, format, -1, -1);
            calculate_estimated_performance();
            return;
        }

        rgl_config.m_at_0x20 = cfg_20;
        rgl_config.m_at_0x24 = cfg_24;
        rgl_config.m_at_0x2c = cfg_24;
        rgl_config.m_at_0x30 = cfg_24;
        rgl_config.m_at_0x8c = cfg_8c;
        rgl_config.m_at_0x28 = cfg_24;
        rgl_config.m_at_0x3c = cfg_24;
        rgl_config.m_at_0xd8 = cfg_d8;
        rgl_config.m_at_0x128 = cfg_128;
        rgl_config.m_at_0x124 = cfg_124;
        rgl_config.m_at_0x12c = cfg_12c;
        rgl_config.m_at_0x120 = cfg_120;
        rgl_config.m_at_0x118 = cfg_118;
        rgl_config.m_at_0x00 = quality;

        switch (quality)
        {
        case 0:
            cfg_40 = 0;
            rgl_config.m_at_0x04 = 0;
            cfg_44 = 0;
            break;
        case 1:
            cfg_40 = 5;
            rgl_config.m_at_0x04 = 1;
            cfg_44 = 1;
            break;
        case 2:
            cfg_40 = 10;
            rgl_config.m_at_0x04 = 2;
            cfg_44 = 3;
            break;
        case 3:
            cfg_40 = 20;
            rgl_config.m_at_0x04 = 3;
            cfg_44 = 5;
            break;
        case 4:
            cfg_40 = 40;
            rgl_config.m_at_0x04 = 4;
            cfg_44 = 10;
            break;
        case 5:
        {
            int v = (int)(rgl_pc_performance_ratio * 100.0f);
            if (v >= 0x97)
                v = 0x96;
            else if (v < 0x50)
                v = 0x50;
            cfg_40 = v;
            rgl_config.m_at_0x04 = 5;
            cfg_44 = 99;
            break;
        }
        default:
            rgl_config.m_at_0x04 = quality;
            break;
        }

        rgl_config.m_at_0x40 = cfg_40;
        rgl_config.m_at_0x44 = cfg_44;
        rgl_config.m_at_0x38 = cfg_38;
        rgl_config.m_at_0x94 = cfg_94;
        rgl_config.m_at_0xa8 = cfg_a8;
        rgl_config.m_at_0x98 = cfg_98;
        rgl_config.m_at_0x134 = cfg_134;
        m_314 = 1;
        rgl_config.m_at_0x130 = cfg_130;
        rgl_HDR_mode_selected = selected_hdr != 0;
        rgl_DOF_mode_selected = selected_dof != 0;
        update_widgets(flag, format, quality, quality);
        calculate_estimated_performance();
    }

    // WBRE_EQUIV _ZN23Graphics_options_window31calculate_estimated_performanceEv: same perf formula, clamps, string formatting and widget calls; GCC scheduling/frame layout and float/double conversion order differ
    void calculate_estimated_performance()
    {
        float detail = 100.0f;
        if (rgl_config.m_at_0x2c != 0)
            detail = (rgl_config.m_at_0x98 * 0.05f + 1.0f) * 100.0f;

        float quality = rgl_config.m_at_0x40 < 100 ? (float)rgl_config.m_at_0x40 * 0.45f : 45.0f;
        float shadows = rgl_config.m_at_0x44 < 5 ? (float)rgl_config.m_at_0x44 * 0.48f : 2.3999998569488525f;

        float perf = (rgl_config.m_at_0x94 * 0.05f + 1.0f) *
                     (shadows + quality + (float)rgl_config.m_at_0x28 * 0.5f +
                      (float)rgl_config.m_at_0x20 * 0.2f + detail) *
                     ((float)rgl_config.m_at_0x38 * 0.0005f + 1.0f);

        if (rgl_config.m_at_0x30 == 0)
        {
            if (rgl_config.m_at_0x8c == 2 && rgl_HLSL_mode != 0)
                perf *= 1.2f;
        }
        else
        {
            if (rgl_config.m_at_0x118 > 1)
                perf *= 1.05f;
            if (rgl_HLSL_mode == 0)
                perf *= 1.04f;
            else
            {
                perf *= 1.045f;
                if (rgl_config.m_at_0x8c == 2)
                    perf *= 1.2f;
            }
        }
        if (rgl_HLSL_mode != 0)
            perf *= (float)(1 - rgl_config.m_at_0xd8) * 0.105f + 1.0f;

        perf *= (float)rgl_config.m_at_0x120 * 0.03f + 1.0f;
        perf *= (float)rgl_config.m_at_0x3c * 0.03f + 1.0f;
        perf *= ((float)rgl_config.m_at_0xa8 + 900.0f) / 1000.0f;

        double width_factor;
        double height_factor;
        if (rgl_config.m_at_0xf4 <= 0)
        {
            width_factor = 1.1436363636363636;
            height_factor = 1.1498823529411766;
        }
        else
        {
            width_factor = ((float)rgl_window_manager.m_c38 + 300.0f) * 0.1 / 1100.0 + 1.0;
            height_factor = ((float)rgl_window_manager.m_client_height + 250.0f) * 0.1 / 850.0 + 1.0;
        }

        perf = (float)((double)perf * width_factor);
        perf = (float)((double)perf * height_factor);

        if (rgl_HDR_mode_selected)
        {
            perf *= 1.08f;
            if (rgl_config.m_at_0x128 > 1)
                perf *= 1.025f;
            if (rgl_config.m_at_0x12c != 0)
                perf *= 1.01f;
        }
        if (rgl_DOF_mode_selected)
            perf *= 1.095f;

        float value = ((rgl_config.m_at_0x130 - 75.0f) / 100.0f * 0.15f + 0.5f) *
                      ((float)rgl_config.m_at_0x100 * 0.025f + 1.0f) * perf;
        int estimate = (int)(rgl_pc_performance_ratio * 20000.0f / (value * 0.8f + 80.0f));

        char buf[0x100];
        rgl_snprintf(buf, 0x100, language_manager.get_text(rglString("ui_estimated_performance")).char_p(),
                     estimate);
        for (char *p = buf + 1; *p != 0; p++)
        {
            if (*p == ' ' && p[-1] == ':')
                *p = '\n';
        }
        m_2e0->set_text(rglString(buf));
        m_2e0->update_text();
    }

  private:
    char pad_150[0x2e0 - 0x150]; // 0x150
    rglWidget_base *m_2e0;       // 0x2e0
    char pad_2e8[0x314 - 0x2e8]; // 0x2e8
    unsigned char m_314;         // 0x314
};

#endif
