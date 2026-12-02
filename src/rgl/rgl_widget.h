// rglWidget_base: UI widget base class.

#ifndef WBRE_RGL_WIDGET_H
#define WBRE_RGL_WIDGET_H

#include "rgl_string.h"

extern unsigned long rgl_cur_msec[5]; // per timer type

enum rglWindow_event
{
    RGL_WINDOW_EVENT_NONE = 0
};

class rglWidget_base
{
  public:
    virtual ~rglWidget_base();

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

    // Virtual functions in vtable order (placeholders fill unknown slots).
    virtual void _vpad1() {}
    virtual void _vpad2() {}
    virtual void _vpad3() {}
    virtual void _vpad4() {}
    virtual void _vpad5() {}
    virtual void _vpad6() {}
    virtual void _vpad7() {}
    virtual void _vpad8() {}
    virtual void _vpad9() {}
    virtual void _vpad10() {}
    virtual void _vpad11() {}
    virtual void _vpad12() {}
    virtual void _vpad13() {}
    virtual void _vpad14() {}
    virtual void _vpad15() {}
    virtual void set_value_i(int v)
    {
        value_i = v;
    }
    virtual int get_value_i()
    {
        return value_i;
    }
    virtual void _vpad16() {}
    virtual void _vpad17() {}
    virtual void _vpad18() {}
    virtual void _vpad19() {}
    virtual bool get_event(rglWindow_event e)
    {
        unsigned int ev = events;
        events = ev & ~((unsigned int)e);
        return (ev & (unsigned int)e) != 0;
    }
    virtual int get_type()
    {
        return 0;
    }

    bool mark_highlight() const
    {
        return false;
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

    void unhide()
    {
        flags &= ~1u;
    }

    void disable()
    {
        flags |= 2;
    }

    void undisable()
    {
        flags &= ~2u;
    }

    void set_value_f(float v)
    {
        value_f = v;
    }

    float get_value_f()
    {
        return value_f;
    }

    void set_text_color(const unsigned int &c)
    {
        color = c;
    }

    void set_highlight_text_color(const unsigned int &c)
    {
        highlight_color = c;
    }

    void set_text_is_password(const bool &v)
    {
        text_is_password = v;
    }

    bool check_event(rglWindow_event e)
    {
        return (events & (unsigned int)e) != 0;
    }

    void clear_events()
    {
        events = 0;
    }

  private:
    char pad_8[0x10];              // vptr occupies 0x00-0x08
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
    char pad_d1[0xd8 - 0xd1];
    unsigned int events; // 0xd8
    char pad_dc[0xe0 - 0xdc];
    unsigned int task_condition; // 0xe0
    unsigned int task;           // 0xe4
    rglString tooltip_text;      // 0xe8
    char pad_180[0x1c4 - 0x180];

  protected:
    unsigned int flags; // 0x1c4
    char pad_1c8[0x222 - 0x1c8];
    bool highlighted; // 0x222
    char pad_223[0x230 - 0x223];

  private:
    rglString text; // 0x230
    char pad_2c8[0x2d8 - 0x2c8];
    bool text_is_password; // 0x2d8
    char pad_2d9[0x2e0 - 0x2d9];
    unsigned int color;           // 0x2e0
    unsigned int highlight_color; // 0x2e4
    char pad_2e8[0x2f8 - 0x2e8];
    int value_i; // 0x2f8
    char pad_2fc[0x304 - 0x2fc];
    float value_f; // 0x304
};

#endif
