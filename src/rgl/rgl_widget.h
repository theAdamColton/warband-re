// rglWidget_base: UI widget base class.
#include <algorithm>

#ifndef WBRE_RGL_WIDGET_H
#define WBRE_RGL_WIDGET_H

#include "rgl_entity.h"
#include "rgl_font.h"
#include "rgl_resource_manager.h"
#include "rgl_string.h"
#include "rgl_timer.h"
#include "rgl_vec.h"
#include "../../include/rgl_window_manager.h"

class rglRender_context;

extern unsigned long rgl_cur_msec[5]; // per timer type
extern rglFont *rgl_default_font;

extern float rgl_measure_text_width(float scale, const rglFont *font, const rglString *text);

// rglWindow_event lives in rgl_window_manager.h (dispatch_message needs it).

enum rglWidget_mesh_kind
{
    RGL_WIDGET_MESH_0 = 0,
    RGL_WIDGET_MESH_1 = 1,
    RGL_WIDGET_MESH_2 = 2,
    RGL_WIDGET_MESH_4 = 4,
    RGL_WIDGET_MESH_6 = 6,
    RGL_WIDGET_MESH_8 = 8
};

class rglWidget_base
{
  public:
    rglWidget_base() __attribute__((noinline))
    {
        init();
    }

  protected:
    struct no_init
    {
    };
    rglWidget_base(no_init) __attribute__((always_inline))
    {
        init();
    }

    void init() __attribute__((always_inline))
    {
        f_198 = true;
        position.x = 0;
        position.y = 0;
        local_position.x = 0;
        local_position.y = 0;
        parent = 0;
        flags = 0;
        timer_08.start_msec = rgl_cur_msec[timer_08.type] - 100000;
        for (int i = 0; i < 10; i++)
        {
            meshes[i] = 0;
            mesh_flags[i] = false;
        }
        mesh_flags[0] = true;
        mesh_flags[4] = true;
        m_font = 0;
        f_2dc = 0x11;
        text_position.x = 0.005f;
        text_position.y = 0;
        text_size.x = 0.024f;
        text_size.y = 0.024f;
        color = 0xff000000;
        highlight_color = 0xff000000;
        text_is_password = false;
        events = 0;
        f_dc = 0;
        task_condition = 0;
        task = 0;
        f_2f0 = 0;
        value_i = 0;
        f_2fc = 0;
        f_300 = 1;
        value_f = 0;
        f_308 = 0;
        f_30c = 1.0f;
        highlighted = false;
        f_223 = false;
        size_min.x = 0;
        size_min.y = 0;
        layout_size.x = 0;
        layout_size.y = 0;
        color_anim_duration = -1.0f;
        f_7c = -1.0f;
        f_80 = -1.0f;
        f_84 = -1.0f;
        size_anim_duration = -1.0f;
        position_anim_duration = -1.0f;
        color_animating = false;
        f_d1 = false;
        f_d2 = false;
        f_d3 = false;
        size_animating = false;
        position_animating = false;
        size.x = 1.0f;
        size.y = 1.0f;
        tooltip_state = 0;
        f_310 = 0;
    }

  public:
    virtual ~rglWidget_base();

    void start_color_animation(float duration, unsigned int target_color)
    {
        color_anim_duration = duration;
        color_anim_target = target_color;
        color_animating = true;
        anim_timer.start_msec = rgl_cur_msec[anim_timer.type];
        color_anim_source = color;
    }

    void start_size_animation(float duration, const rglVec2 &target)
    {
        size_anim_duration = duration;
        size_timer.start_msec = rgl_cur_msec[size_timer.type];
        size_anim_target = target;
        size_animating = true;
        size_anim_source = size;
    }

    void start_position_animation(float duration, const rglVec2 &target)
    {
        position_anim_duration = duration;
        position_timer.start_msec = rgl_cur_msec[position_timer.type];
        position_anim_target = target;
        position_animating = true;
        position_anim_source = position;
    }

    void add_tooltip(const rglString &text);

    void get_text(rglString &out) const
    {
        out = text;
    }

    void set_position(const rglVec2 &p);
    void move_position(const rglVec2 &delta);

    // Virtual functions in vtable order (placeholders fill unknown slots).
    virtual void set_tooltip_text(const rglString &text)
    {
        tooltip_text = text;
    }
    virtual bool mark_highlight() const
    {
        return false;
    }
    virtual void tick_tooltip();
    virtual void open_tooltip();
    virtual void _vpad5() {}
    virtual void _vpad6() {}
    virtual void tick(float);
    virtual void calculate_size_from_meshes();
    virtual void _vpad9() {}
    virtual void start_alpha_animation(float duration, unsigned int target)
    {
        f_7c = duration;
        alpha_anim_target = target;
        f_d1 = true;
        timer_28.start_msec = rgl_cur_msec[timer_28.type];
        alpha_anim_source = color;
    }
    virtual void start_hilight_color_animation(float duration, unsigned int target)
    {
        f_80 = duration;
        hilight_color_anim_target = target;
        f_d2 = true;
        timer_38.start_msec = rgl_cur_msec[timer_38.type];
        hilight_color_anim_source = highlight_color;
    }
    virtual void start_hilight_alpha_animation(float duration, unsigned int target)
    {
        f_84 = duration;
        hilight_alpha_anim_target = target;
        f_d3 = true;
        timer_48.start_msec = rgl_cur_msec[timer_48.type];
        hilight_alpha_anim_source = highlight_color;
    }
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
    virtual float get_value_f()
    {
        return value_f;
    }
    // vtable slot 23 (+0xa8) in the target binary (was an unidentified _vpad18 stub).
    virtual bool check_event(rglWindow_event e)
    {
        return (events & (unsigned int)e) != 0;
    }
    virtual void clear_events()
    {
        events = 0;
    }
    virtual bool get_event(rglWindow_event e)
    {
        unsigned int ev = events;
        events = ev & ~((unsigned int)e);
        return (ev & (unsigned int)e) != 0;
    }
    virtual void add_event(rglWindow_event e)
    {
        events |= (unsigned int)e;
        f_dc |= (unsigned int)e;
    }
    virtual void _vpad20() {}
    virtual void _vpad21() {}
    virtual void _vpad22() {}
    virtual void update_child(rglWidget_base *child)
    {
        (void)child;
    }
    virtual void update_children() {}
    virtual void set_size(const rglVec2 &s);
    virtual void set_size_min(const rglVec2 &s);
    virtual void set_text_size(const rglVec2 &s) __attribute__((noinline));
    virtual void set_text_position(const rglVec2 &p)
    {
        if (f_2dc & 1)
            f_2dc &= ~1;
        text_position = p;
    }
    virtual void set_text_flags(const unsigned int &flags)
    {
        f_2dc = flags;
        update_text();
    }
    virtual void add_text_flags(const unsigned int &flags)
    {
        f_2dc |= flags;
        update_text();
    }
    virtual void set_mesh(rglWidget_mesh_kind kind, rglMesh *mesh)
    {
        mesh->rescale_mesh_2d(size_min, layout_size);
        set_raw_mesh(kind, mesh);
    }
    virtual void set_mesh(rglWidget_mesh_kind kind, rglMesh *mesh, const rglVec2 &a, const rglVec2 &b)
    {
        mesh->rescale_mesh_2d(a, b);
        set_raw_mesh(kind, mesh);
    }
    virtual void set_raw_mesh(rglWidget_mesh_kind kind, rglMesh *mesh)
    {
        if (meshes[kind])
            delete meshes[kind];
        meshes[kind] = mesh;
    }
    virtual void set_mesh_repeat_x(rglWidget_mesh_kind kind, rglMesh *mesh, const rglVec2 &a,
                                   const rglVec2 &b)
    {
        mesh->rescale_mesh_2d_repeat_x(a, b, 0.0f, 0);
        set_raw_mesh(kind, mesh);
    }
    virtual float set_mesh_with_begin_mid_end_vertical(rglWidget_mesh_kind kind, const rglString &begin,
                                                       const rglString &mid, const rglString &end,
                                                       const rglVec2 &a, const rglVec2 &b);
    virtual float set_mesh_with_begin_mid_end_horizontal(const rglWidget_mesh_kind &kind,
                                                         const rglString &begin, const rglString &mid,
                                                         const rglString &end, const rglVec2 &a,
                                                         const rglVec2 &b);
    virtual void set_mesh_as_frame(const rglWidget_mesh_kind &kind, const rglString &begin,
                                   const rglString &mid, const rglVec2 &a, const rglVec2 &b, const float &c);
    virtual bool handle_event(rglWindow_event e);
    virtual void handle_tasks();
    virtual void focus_released();
    virtual void focus_obtained();
    // WBRE_WIP _ZN14rglWidget_base11update_textEv: fails fuzz --runs 1500 --seed 0x9e3779b97f4a7c15 (run #561): stop mismatch: target=ret vs ours=fault:0x0; was EQUIV: same mesh creation/material/new-mesh set_mesh, f_223 sorting-key fixups, password asterisk loop and add_text branches, set_text_color call and returned vec2; GCC inlines the virtual set_mesh body and orders the password/font tests differently, giving a smaller frame (1047 vs 1253 bytes)
    virtual rglVec2 update_text() __attribute__((noinline))
    {
        if (!meshes[6])
        {
            rglMesh *mesh = new rglMesh();
            mesh->material = rgl_rm.get_ui_font_material();
            set_mesh(RGL_WIDGET_MESH_6, mesh);
        }
        if (f_223)
        {
            rglMesh *mesh = meshes[6];
            if (mesh->f_2c4 != 1)
            {
                mesh->f_2c4 = 1;
                mesh->sorting_key_valid = false;
            }
            if (mesh->vertex_data_id != 1)
            {
                mesh->vertex_data_id = 1;
                mesh->sorting_key_valid = false;
            }
        }
        rglVec2 result;
        if (text_is_password)
        {
            rglString stars;
            for (int i = 0; i < text.get_length(); i++)
                stars.append('*');
            meshes[6]->clear();
            if (m_font)
                result = m_font->add_text(stars, text_position.y, text_size, *meshes[6], -1u, text_position.x,
                                          layout_size.x, f_2dc, 0.3f);
            else
                result = rgl_default_font->add_text(stars, text_position.y, text_size, *meshes[6], -1u,
                                                    text_position.x, layout_size.x, f_2dc, 0.3f);
        }
        else
        {
            meshes[6]->clear();
            if (m_font)
                result = m_font->add_text(text, text_position.y, text_size, *meshes[6], -1u, text_position.x,
                                          layout_size.x, f_2dc, 0.3f);
            else
                result = rgl_default_font->add_text(text, text_position.y, text_size, *meshes[6], -1u,
                                                    text_position.x, layout_size.x, f_2dc, 0.3f);
        }
        set_text_color(color);
        return rglVec2{text_position.x + result.x, result.y};
    }
    virtual void set_text_color(const unsigned int &c);
    virtual void set_highlight_text_color(const unsigned int &c)
    {
        highlight_color = c;
    }
    virtual void set_text_font(rglFont *font)
    {
        m_font = font;
        update_text();
    }
    virtual double set_text(const rglString &text);
    virtual void _vpad45() {}
    virtual float get_text_width() const
    {
        const rglFont *font = m_font;
        float scale = text_size.x;
        if (font)
            return rgl_measure_text_width(scale, font, &text);
        return rgl_measure_text_width(scale, rgl_default_font, &text);
    }
    virtual void add_extra_text(const rglString &text, const rglVec2 &pos);
    virtual void hide()
    {
        flags |= 1;
    }
    virtual void unhide()
    {
        flags &= ~1u;
    }
    virtual void _vpad50() {}
    virtual void _vpad51() {}
    virtual int get_type()
    {
        return 0;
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

    void set_text_is_password(const bool &v)
    {
        text_is_password = v;
    }

  protected:
    rglTimer timer_08;                      // 0x08
    rglTimer anim_timer;                    // 0x18 color animation
    rglTimer timer_28;                      // 0x28
    rglTimer timer_38;                      // 0x38
    rglTimer timer_48;                      // 0x48
    rglTimer size_timer;                    // 0x58
    rglTimer position_timer;                // 0x68
    float color_anim_duration;              // 0x78
    float f_7c;                             // 0x7c
    float f_80;                             // 0x80
    float f_84;                             // 0x84
    float size_anim_duration;               // 0x88
    float position_anim_duration;           // 0x8c
    rglVec2 position_anim_target;           // 0x90
    rglVec2 size_anim_target;               // 0x98
    unsigned int color_anim_target;         // 0xa0
    unsigned int alpha_anim_target;         // 0xa4
    unsigned int hilight_color_anim_target; // 0xa8
    unsigned int hilight_alpha_anim_target; // 0xac
    rglVec2 position_anim_source;           // 0xb0
    rglVec2 size_anim_source;               // 0xb8
    unsigned int color_anim_source;         // 0xc0
    unsigned int alpha_anim_source;         // 0xc4
    unsigned int hilight_color_anim_source; // 0xc8
    unsigned int hilight_alpha_anim_source; // 0xcc
    bool color_animating;                   // 0xd0
    bool f_d1;                              // 0xd1
    bool f_d2;                              // 0xd2
    bool f_d3;                              // 0xd3
    bool size_animating;                    // 0xd4
    bool position_animating;                // 0xd5
    char pad_d6[0xd8 - 0xd6];
    unsigned int events;         // 0xd8
    int f_dc;                    // 0xdc
    unsigned int task_condition; // 0xe0
    unsigned int task;           // 0xe4
    rglString tooltip_text;      // 0xe8
    int tooltip_state;           // 0x180 2: showing the overlay
    rglTimer timer_188;          // 0x188
    bool f_198;                  // 0x198

  public:
    rglVec2 size;           // 0x19c
    rglVec2 position;       // 0x1a4
    rglVec2 local_position; // 0x1ac
    rglVec2 layout_size;    // 0x1b4
    rglVec2 size_min;       // 0x1bc

  public:
    unsigned int flags;  // 0x1c4
    rglMesh *meshes[10]; // 0x1c8
    bool mesh_flags[10]; // 0x218
    bool highlighted;    // 0x222
    bool f_223;          // 0x223
    rglFont *m_font;     // 0x228

  protected:
    rglString text; // 0x230

  protected:
    rglVec2 text_position; // 0x2c8
    rglVec2 text_size;     // 0x2d0
    bool text_is_password; // 0x2d8
    int f_2dc;             // 0x2dc

  public:
    unsigned int color;           // 0x2e0
    unsigned int highlight_color; // 0x2e4

  public:
    rglWidget_base *parent; // 0x2e8

  public:
    void *f_2f0; // 0x2f0

  public:
    int value_i;   // 0x2f8
    int f_2fc;     // 0x2fc
    int f_300;     // 0x300
    float value_f; // 0x304
    float f_308;   // 0x308
    float f_30c;   // 0x30c

  public:
    float f_310; // 0x310
};

// WBRE_EQUIV _ZN14rglWidget_base17set_mesh_as_frameERK19rglWidget_mesh_kindRK9rglStringS5_RK7rglVec2S8_RKf: same four copies, the four repeat_x/repeat_y edge rescales, the three add_mesh_aux calls and the deletion order; only vector-argument evaluation order and stack frame allocation differ (1071 vs 1103 bytes)
inline void rglWidget_base::set_mesh_as_frame(const rglWidget_mesh_kind &kind, const rglString &begin,
                                              const rglString &mid, const rglVec2 &a, const rglVec2 &b,
                                              const float &c)
{
    rglMesh *left_mesh = rgl_rm.get_mesh(mid)->create_copy();
    rglMesh *right_mesh = rgl_rm.get_mesh(mid)->create_copy();
    rglMesh *bottom_mesh = rgl_rm.get_mesh(begin)->create_copy();
    rglMesh *top_mesh = rgl_rm.get_mesh(begin)->create_copy();
    left_mesh->recompute_bounding_box();
    right_mesh->recompute_bounding_box();
    bottom_mesh->recompute_bounding_box();
    top_mesh->recompute_bounding_box();

    top_mesh->rescale_mesh_2d_repeat_x(rglVec2{a.x + c, a.y}, rglVec2{b.x - c, a.y + c}, c, 0);
    bottom_mesh->rescale_mesh_2d_repeat_x(rglVec2{a.x + c, b.y - c}, rglVec2{b.x - c, b.y}, c, 1);
    left_mesh->rescale_mesh_2d_repeat_y(rglVec2{a.x, a.y + c}, rglVec2{a.x + c, b.y - c}, c, 0);
    right_mesh->rescale_mesh_2d_repeat_y(rglVec2{b.x - c, a.y + c}, rglVec2{b.x, b.y - c}, c, 1);

    {
        rglMatrix_frame frame;
        frame.identity();
        top_mesh->add_mesh_aux(bottom_mesh, frame, -1, 0xffffffff, false);
    }
    {
        rglMatrix_frame frame;
        frame.identity();
        top_mesh->add_mesh_aux(left_mesh, frame, -1, 0xffffffff, false);
    }
    {
        rglMatrix_frame frame;
        frame.identity();
        top_mesh->add_mesh_aux(right_mesh, frame, -1, 0xffffffff, false);
    }
    set_raw_mesh(kind, top_mesh);
    delete left_mesh;
    delete right_mesh;
    delete bottom_mesh;
}

// WBRE_EQUIV _ZN14rglWidget_base13set_text_sizeERK7rglVec2: register allocation and spill ordering of the update_text result differ; same calls and values
inline void rglWidget_base::set_text_size(const rglVec2 &s)
{
    if (f_2dc & 2)
        f_2dc &= ~2;
    text_size = s;
    if ((f_2dc & 0x300) == 0x200)
        set_size(rglVec2{1.0f, 0.75f});
    if (f_2dc & 0x200)
    {
        rglVec2 result = update_text();
        set_size((f_2dc & 0x100) ? rglVec2{layout_size.x, result.y} : result);
        text_position.y = result.y - 0.63f * text_size.y;
        update_text();
    }
}

inline void rglWidget_base::add_extra_text(const rglString &text, const rglVec2 &pos)
{
    if (m_font)
        m_font->add_text(text, pos.y, text_size, *meshes[6], -1u, pos.x, layout_size.x, 0, 0.3f);
    else
        rgl_default_font->add_text(text, pos.y, text_size, *meshes[6], -1u, pos.x, layout_size.x, 0, 0.3f);
    if (f_223)
    {
        rglMesh *mesh = meshes[6];
        if (mesh->f_2c4 != 1)
        {
            mesh->f_2c4 = 1;
            mesh->sorting_key_valid = false;
        }
        if (mesh->vertex_data_id != 1)
        {
            mesh->vertex_data_id = 1;
            mesh->sorting_key_valid = false;
        }
    }
}

#endif
