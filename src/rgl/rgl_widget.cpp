// rglWidget_base: UI widget base class.

#include "rgl_string.h"

extern unsigned long rgl_cur_msec[5]; // per timer type

class rglWidget_base
{
  public:
    void start_color_animation(float duration, unsigned int target_color);
    void add_tooltip(const rglString &text);
    void set_tooltip_text(const rglString &text);
    void get_text(rglString &out) const;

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
    char pad_d1[0xe8 - 0xd1];
    rglString tooltip_text; // 0xe8
    char pad_100[0x230 - 0x100];
    rglString text; // 0x230
    char pad_248[0x2e0 - 0x248];
    unsigned int color; // 0x2e0
};

void rglWidget_base::start_color_animation(float duration, unsigned int target_color)
{
    color_anim_duration = duration;
    color_anim_target = target_color;
    color_animating = true;
    anim_start_msec = rgl_cur_msec[timer_type];
    color_anim_source = color;
}

void rglWidget_base::add_tooltip(const rglString &text)
{
    tooltip_text = text;
}

void rglWidget_base::set_tooltip_text(const rglString &text)
{
    tooltip_text = text;
}

void rglWidget_base::get_text(rglString &out) const
{
    out = text;
}
