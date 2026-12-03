// rglSimple_button: simple button widget.

#ifndef WBRE_RGL_SIMPLE_BUTTON_H
#define WBRE_RGL_SIMPLE_BUTTON_H

#include "../../include/rgl_window_manager.h"
#include "rgl_button.h"

class rglSimple_button : public rglButton_base
{
  public:
    ~rglSimple_button() {}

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

  private:
    char pad_314[4];        // 0x314
    bool field_318;         // 0x318
    unsigned int flags_31c; // 0x31c
};

#endif
