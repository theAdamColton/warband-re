// rglSimple_button: simple button widget.

#ifndef WBRE_RGL_SIMPLE_BUTTON_H
#define WBRE_RGL_SIMPLE_BUTTON_H

#include "../../include/rgl_window_manager.h"
#include "rgl_button.h"

class rglSimple_button : public rglButton_base
{
  public:
    rglSimple_button()
    {
        field_318 = false;
        flags_31c = 0;
    }

    ~rglSimple_button() {}

    virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b)
    {
        if (!(flags_31c & 1))
        {
            if (!field_318)
            {
                state_314 = 1;
                mesh_flags[4] = true;
                mesh_flags[5] = false;
                mesh_flags[3] = false;
            }
            else
            {
                state_314 = 0;
                mesh_flags[4] = false;
                mesh_flags[3] = true;
                mesh_flags[5] = false;
            }
        }
        else
        {
            if (!value_i)
            {
                state_314 = 1;
                mesh_flags[4] = true;
                mesh_flags[5] = false;
                mesh_flags[3] = false;
            }
            else
            {
                state_314 = 0;
                mesh_flags[4] = false;
                mesh_flags[3] = true;
                mesh_flags[5] = false;
            }
        }
        rglWidget_base::render(ctx, time, a, b);
    }

    virtual int get_type()
    {
        return 1;
    }

    virtual bool handle_event(rglWindow_event e)
    {
        bool r = false;
        if (flags_31c & 1)
        {
            if (e & 0x10)
            {
                if ((flags_31c & 2) && value_i != 0)
                {
                    r = true;
                }
                else
                {
                    rgl_window_manager.play_click_sound();
                    field_318 = !field_318;
                    add_event((rglWindow_event)0x10000);
                    value_i = (value_i == 0) ? 1 : 0;
                    r = true;
                }
            }
        }
        else
        {
            if (e & 4)
                field_318 = false;
            else if (e & 0x10)
            {
                r = true;
                rgl_window_manager.play_click_sound();
                field_318 = true;
            }
            else if ((e & 8) && field_318)
            {
                add_event((rglWindow_event)0x10000);
                r = true;
                field_318 = false;
            }
        }
        if (rglWidget_base::handle_event(e))
            r = true;
        return r;
    }

  public:
    bool field_318; // 0x318

  private:
    char pad_319[3];
    unsigned int flags_31c; // 0x31c
};

#endif
