// rglText_box and rglText_box_simple: text input widgets.

#ifndef WBRE_RGL_TEXT_BOX_H
#define WBRE_RGL_TEXT_BOX_H

#include "rgl_button.h"

#include "../../include/rgl_window_manager.h"

class rglText_box : public rglButton_base
{
  public:
    rglText_box()
    {
        f_330 = false;
        f_328 = false;
        has_focus = false;
        f_32a = false;
        f_32c = 0x1c;
    }

    ~rglText_box()
    {
        if (has_focus)
        {
            has_focus = false;
            rgl_window_manager.m_4ea4 = false;
            add_event((rglWindow_event)0x10000);
            rgl_window_manager.m_18 = nullptr;
        }
    }
    virtual void set_value_i(int v)
    {
        if (f_330)
        {
            value_i = v;
            if (f_300 - f_2fc <= 0)
            {
                value_i = -1;
                set_text(rglString(""));
            }
            else
            {
                int clamped = v;
                if (clamped < f_2fc)
                    clamped = f_2fc;
                else if (clamped >= f_300)
                    clamped = f_300 - 1;
                value_i = clamped;
                rglString s;
                s.append(value_i);
                set_text(s);
            }
        }
    }
    bool is_language_chinese();
    virtual int get_type()
    {
        return 6;
    }

    virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b)
    {
        if (has_focus)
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

    virtual void focus_released();

    virtual void focus_obtained()
    {
        if (rgl_window_manager.m_18 && rgl_window_manager.m_18 != this)
            rgl_window_manager.m_18->focus_released();
        if (rgl_window_manager.m_18 != this)
        {
            has_focus = true;
            rgl_window_manager.m_18 = this;
            focus_timer.start_msec = rgl_cur_msec[focus_timer.type];
            rgl_window_manager.m_4ea4 = true;
        }
    }

  protected:
    rglTimer focus_timer; // 0x318
    bool f_328;           // 0x328
    bool has_focus;       // 0x329
    bool f_32a;           // 0x32a
    char pad_32b[1];      // 0x32b
    int f_32c;            // 0x32c
    bool f_330;           // 0x330
    char pad_331[7];      // 0x331
};

class rglText_box_simple : public rglText_box
{
  public:
    virtual int get_type()
    {
        return 7;
    }
    virtual void set_text_box_width(const float &w);
};

#endif
