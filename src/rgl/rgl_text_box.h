// rglText_box and rglText_box_simple: text input widgets.

#ifndef WBRE_RGL_TEXT_BOX_H
#define WBRE_RGL_TEXT_BOX_H

#include "rgl_widget.h"

class rglText_box : public rglWidget_base
{
  public:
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

  protected:
    rglTimer focus_timer; // 0x318
    bool f_328;           // 0x328
    bool has_focus;       // 0x329
    char pad_32a[6];      // 0x32a
    bool f_330;           // 0x330
};

class rglText_box_simple : public rglWidget_base
{
  public:
    virtual int get_type()
    {
        return 7;
    }
};

#endif
