// rglWidget_base: UI widget base class.

#ifndef WBRE_RGL_WIDGET_H
#define WBRE_RGL_WIDGET_H

#include "rgl_string.h"

extern unsigned long rgl_cur_msec[5]; // per timer type

class rglWidget_base
{
  public:
    void start_color_animation(float duration, unsigned int target_color)
    {
        color_anim_duration = duration;
        color_anim_target = target_color;
        color_animating = true;
        anim_start_msec = rgl_cur_msec[timer_type];
        color_anim_source = color;
    }

    void add_tooltip(const rglString &text);

    void set_tooltip_text(const rglString &text)
    {
        tooltip_text = text;
    }

    void get_text(rglString &out) const
    {
        out = text;
    }

    void update_child(rglWidget_base *child)
    {
        (void)child;
    }

    void update_children() {}

    bool mark_highlight() const
    {
        return false;
    }

    int get_type()
    {
        return 0;
    }

    void set_value_i(int v)
    {
        value_i = v;
    }

    int get_value_i()
    {
        return value_i;
    }

    void set_task_condition(unsigned int v)
    {
        task_condition = v;
    }

    void set_task(unsigned int v)
    {
        task = v;
    }

    void add_task(unsigned int v)
    {
        task |= v;
    }

    void hide()
    {
        flags |= 1;
    }

  private:
    char pad_0[0x18];
    int timer_type;                // 0x18
    unsigned long anim_start_msec; // 0x20
    char pad_28[0x78 - 0x28];
    float color_anim_duration; // 0x78
    char pad_7c[0xa0 - 0x7c];
    unsigned int color_anim_target; // 0xa0
    char pad_a4[0xc0 - 0xa4];
    unsigned int color_anim_source; // 0xc0
    char pad_c4[0xd0 - 0xc4];
    bool color_animating; // 0xd0
    char pad_d1[0xe0 - 0xd1];
    unsigned int task_condition; // 0xe0
    unsigned int task;           // 0xe4
    rglString tooltip_text;      // 0xe8
    char pad_180[0x1c4 - 0x180];
    unsigned int flags; // 0x1c4
    char pad_1c8[0x230 - 0x1c8];
    rglString text; // 0x230
    char pad_2c8[0x2e0 - 0x2c8];
    unsigned int color; // 0x2e0
    char pad_2e4[0x2f8 - 0x2e4];
    int value_i; // 0x2f8
};

#endif
