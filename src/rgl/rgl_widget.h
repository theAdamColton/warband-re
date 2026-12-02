// rglWidget_base: UI widget base class.

#ifndef WBRE_RGL_WIDGET_H
#define WBRE_RGL_WIDGET_H

#include "rgl_string.h"
#include "rgl_vec.h"

class rglFont;
class rglMesh;
class rglRender_context;

extern unsigned long rgl_cur_msec[5]; // per timer type
extern rglFont *rgl_default_font;

extern float rgl_measure_text_width(float scale, const rglFont *font, const rglString *text);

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

    void start_size_animation(float duration, const rglVec2 &target)
    {
        size_anim_duration = duration;
        size_anim_start_msec = rgl_cur_msec[size_timer_type];
        size_anim_target = target;
        size_animating = true;
        size_anim_source = size;
    }

    void start_position_animation(float duration, const rglVec2 &target)
    {
        position_anim_duration = duration;
        position_anim_start_msec = rgl_cur_msec[position_timer_type];
        position_anim_target = target;
        position_animating = true;
        position_anim_source = position;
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

    void set_position(const rglVec2 &p);
    void set_size(const rglVec2 &s);
    void set_size_min(const rglVec2 &s);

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
    virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b);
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
    virtual void _vpad20() {}
    virtual void _vpad21() {}
    virtual void _vpad22() {}
    virtual void update_child(rglWidget_base *child)
    {
        (void)child;
    }
    virtual void update_children() {}
    virtual void _vpad25() {}
    virtual void _vpad26() {}
    virtual void _vpad27() {}
    virtual void _vpad28() {}
    virtual void _vpad29() {}
    virtual void _vpad30() {}
    virtual void _vpad31() {}
    virtual void _vpad32() {}
    virtual void _vpad33() {}
    virtual void _vpad34() {}
    virtual void _vpad35() {}
    virtual void _vpad36() {}
    virtual void _vpad37() {}
    virtual void _vpad38() {}
    virtual void _vpad39() {}
    virtual void focus_released();
    virtual void _vpad40() {}
    virtual void _vpad41() {}
    virtual void focus_obtained();
    virtual void _vpad42();
    virtual void _vpad43() {}
    virtual void _vpad44() {}
    virtual void _vpad45() {}
    virtual void _vpad46() {}
    virtual void _vpad47() {}
    virtual float get_text_width() const;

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
    char pad_28[0x58 - 0x28];
    int size_timer_type; // 0x58
    char pad_5c[0x60 - 0x5c];
    unsigned long size_anim_start_msec; // 0x60
    int position_timer_type;            // 0x68
    char pad_6c[0x70 - 0x6c];
    unsigned long position_anim_start_msec; // 0x70
    float color_anim_duration;              // 0x78
    char pad_7c[0x88 - 0x7c];
    float size_anim_duration;       // 0x88
    float position_anim_duration;   // 0x8c
    rglVec2 position_anim_target;   // 0x90
    rglVec2 size_anim_target;       // 0x98
    unsigned int color_anim_target; // 0xa0
    char pad_a4[0xb0 - 0xa4];
    rglVec2 position_anim_source;   // 0xb0
    rglVec2 size_anim_source;       // 0xb8
    unsigned int color_anim_source; // 0xc0
    char pad_c4[0xd0 - 0xc4];
    bool color_animating; // 0xd0
    char pad_d1[0xd4 - 0xd1];
    bool size_animating;     // 0xd4
    bool position_animating; // 0xd5
    char pad_d6[0xd8 - 0xd6];
    unsigned int events; // 0xd8
    char pad_dc[0xe0 - 0xdc];
    unsigned int task_condition; // 0xe0
    unsigned int task;           // 0xe4
    rglString tooltip_text;      // 0xe8
    int tooltip_state;           // 0x180 2: showing the overlay
    char pad_184[0x19c - 0x184];

  public:
    rglVec2 size;           // 0x19c
    rglVec2 position;       // 0x1a4
    rglVec2 local_position; // 0x1ac
    rglVec2 layout_size;    // 0x1b4
    rglVec2 size_min;       // 0x1bc

  protected:
    unsigned int flags;  // 0x1c4
    rglMesh *meshes[10]; // 0x1c8
    char pad_218[3];
    bool f_21b; // 0x21b
    bool f_21c; // 0x21c
    bool f_21d; // 0x21d
    char pad_21e[4];
    bool highlighted; // 0x222
    char pad_223[0x228 - 0x223];
    rglFont *m_font; // 0x228

  private:
    rglString text; // 0x230
    char pad_2c8[0x2d0 - 0x2c8];
    float m_font_size; // 0x2d0
    char pad_2d4[0x2d8 - 0x2d4];
    bool text_is_password; // 0x2d8
    char pad_2d9[0x2e0 - 0x2d9];
    unsigned int color;           // 0x2e0
    unsigned int highlight_color; // 0x2e4

  public:
    rglWidget_base *parent; // 0x2e8

  private:
    char pad_2f0[0x2f8 - 0x2f0];

  protected:
    int value_i; // 0x2f8
    char pad_2fc[4];
    int f_300;     // 0x300
    float value_f; // 0x304
};

#endif
