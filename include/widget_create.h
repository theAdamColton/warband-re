// Free widget-creation helpers shared by the window activate() code.

#ifndef WBRE_WIDGET_CREATE_H
#define WBRE_WIDGET_CREATE_H

#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_popup.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_simple_button.h"
#include "../src/rgl/rgl_slider_widget.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_text_box.h"
#include "../src/rgl/rgl_widget.h"

#include "rgl_window_manager.h"

// The big static in the original TU that the widget_create_* family shares
// (parses a text-settings string and applies it to the widget). Not yet
// reconstructed; left undefined so create_simple_text() keeps its real call
// site. The original takes its rglString parameter by value.
extern void widget_apply_text_settings(rglWidget_base *widget, rglString settings);

// A bare rglWidget_base (0x318 bytes) carrying `text`, configured by
// widget_apply_text_settings(), added to `parent`.
inline rglWidget_base *create_simple_text(rglContainer_widget *parent, const rglString &text,
                                          const rglString &settings)
{
    rglWidget_base *widget = new rglWidget_base();
    widget_apply_text_settings(widget, settings);
    // Slot casts keep the virtual calls plain indirect calls (no speculative
    // devirtualization of the fresh widget or the container).
    typedef void (*set_text_fn)(rglWidget_base *, const rglString &);
    ((set_text_fn *)(*(void ***)widget))[0x198 / sizeof(void *)](widget, text);
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    ((add_child_fn *)(*(void ***)parent))[0x1e8 / sizeof(void *)](parent, widget);
    return widget;
}

// A bare rglWidget_base (0x318 bytes) placed at (x, y), sized (w, h), with its
// text size scaled to 0.7 * h, carrying `text`, added to `parent`.
inline rglWidget_base *create_simple_text(rglContainer_widget *parent, const rglString &text, float x,
                                          float y, float w, float h)
{
    rglWidget_base *widget = new rglWidget_base();
    widget->set_position(rglVec2{x, y});
    widget->set_size(rglVec2{w, h});
    widget->set_text_size(rglVec2{h * 0.7f, h * 0.7f});
    widget->set_text(text);
    // Slot cast keeps the container call a plain indirect call (add_child is
    // defined inline above, so a direct call would get devirtualised).
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    ((add_child_fn *)(*(void ***)parent))[0x1e8 / sizeof(void *)](parent, widget);
    return widget;
}

extern rglWidget_base *create_new_button(rglContainer_widget *, const rglString &, float, float, float,
                                         const rglString &, const rglString &, float, float, float);

rglText_box_simple *widget_create_text_box_simple(rglContainer_widget *parent, rglString const &name,
                                                  rglString const &text, float const &f1, float const &f2,
                                                  float const &f3, float const &f4, int const &unknown);

// WBRE_EQUIV _Z20create_longer_buttonP19rglContainer_widgetRK9rglStringfff: GCC 5.4 picks a different
// register allocation (r12/r13 + cached leas vs rbp/rbx + rematerialised leas), swaps the two string
// stack slots, and reschedules the argument setup; the logic is identical to the original.
inline rglWidget_base *create_longer_button(rglContainer_widget *parent, const rglString &text, float a,
                                            float b, float c)
{
    rglString down("longer_button_down");
    rglString up("longer_button");
    return create_new_button(parent, text, a, b, c, up, down, 9.7f, 0.072f, 0.085f);
}

// WBRE_EQUIV _Z19create_short_buttonP19rglContainer_widgetRK9rglStringfff: GCC 5.4 picks a different
// register allocation (r12/r13 + cached leas vs rbp/rbx + rematerialised leas) and reschedules the
// argument setup; the logic is identical to the original. noinline keeps callers' real out-of-line
// call sites (the original binary has this as its own weak function).
__attribute__((noinline)) inline rglWidget_base *
create_short_button(rglContainer_widget *parent, const rglString &text, float a, float b, float c)
{
    rglString down("short_button_down");
    rglString up("short_button");
    return create_new_button(parent, text, a, b, c, up, down, 3.0f, 0.072f, 0.085f);
}

// WBRE_EQUIV _Z20create_medium_buttonP19rglContainer_widgetRK9rglStringfff: same codegen difference as
// create_short_button() above (noinline keeps callers' real out-of-line call sites).
__attribute__((noinline)) inline rglWidget_base *
create_medium_button(rglContainer_widget *parent, const rglString &text, float a, float b, float c)
{
    rglString down("medium_button_down");
    rglString up("medium_button");
    return create_new_button(parent, text, a, b, c, up, down, 3.7f, 0.072f, 0.085f);
}

// A top-level popup window (rglPopup) pushed onto the window manager's popup list, nudged off the
// origin and (optionally) given a copy of the "load_window" mesh.
// WBRE_EQUIV _Z25widget_create_root_windowRK9rglStringb: identical statements and call sequence;
// GCC 5.4 keeps the window in rbp with the update_children() iterator in rbx (target: rbx/rbp),
// spills the window one slot earlier, rotates the child loop as bottom-tested with the vtable
// reloaded in the latch, and lays the frame out 8 bytes larger (0xb8 vs 0xb0).
inline rglPopup *widget_create_root_window(rglString const &name, bool with_mesh)
{
    rglPopup *window = new rglPopup(name);
    window->local_position.x = -0.00001f;
    window->local_position.y = -0.00001f;
    rglWidget_base *parent = window->parent;
    if (parent != 0)
        parent->update_child(window);
    else
        window->position = window->local_position;
    window->update_children();
    window->set_size(rglVec2{1.00002f, 0.75002f});
    if (with_mesh)
    {
        // Slot cast: the original made a plain indirect set_mesh() call (its slot loaded before the
        // mesh name is built) instead of speculatively inlining rglWidget_base::set_mesh's body.
        typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
        set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)window))[0x120 / sizeof(void *)];
        rglString mesh_name("load_window");
        set_mesh(window, RGL_WIDGET_MESH_0, rgl_rm.get_mesh(mesh_name)->create_copy());
    }
    rgl_window_manager.m_4e98 = true;
    rgl_window_manager.m_popups.push_back(window);
    return window;
}

// A rglSimple_button at (x, y) sized (w, h) using the "button5" mesh set, carrying `text`, added
// to `parent`.
inline rglSimple_button *create_custom_size_button(rglContainer_widget *parent, const rglString &text,
                                                   float x, float y, float w, float h)
{
    rglSimple_button *button = new rglSimple_button();
    button->set_position(rglVec2{x, y});
    button->set_size(rglVec2{w, h});
    // Slot casts keep the set_mesh() calls plain indirect calls (set_mesh is defined inline above, so
    // a direct call would get inlined); the slot is cached in each scope before the mesh name is built,
    // exactly where the original loads it.
    typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
    {
        set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)button))[0x120 / sizeof(void *)];
        rglString up("button5_up");
        set_mesh(button, (rglWidget_mesh_kind)4, rgl_rm.get_mesh(up)->create_copy());
    }
    {
        set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)button))[0x120 / sizeof(void *)];
        rglString down("button5_down");
        set_mesh(button, (rglWidget_mesh_kind)3, rgl_rm.get_mesh(down)->create_copy());
    }
    {
        set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)button))[0x120 / sizeof(void *)];
        rglString highlight("button5_hl");
        set_mesh(button, (rglWidget_mesh_kind)5, rgl_rm.get_mesh(highlight)->create_copy());
    }
    button->set_text(text);
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    ((add_child_fn *)(*(void ***)parent))[0x1e8 / sizeof(void *)](parent, button);
    return button;
}

// A right-pointing arrow button: the "right_arrow" button mesh set, plus a
// "right_arrow_hl" mesh copy scaled by x / z on the highlight track.
inline rglWidget_base *create_right_arrow_button(rglContainer_widget *parent, float a2, float a3, float x,
                                                 float a5, float z)
{
    rglWidget_base *button;
    {
        button = create_new_button(parent, rglString(""), a2, a3, x, rglString("right_arrow"),
                                   rglString("right_arrow_down"), a5, z, 0.085f);
    }
    rglMesh *mesh;
    {
        rglString hl("right_arrow_hl");
        mesh = rgl_rm.get_mesh(hl)->create_copy();
    }
    mesh->scale_vertices(x / z);
    button->set_raw_mesh((rglWidget_mesh_kind)5, mesh);
    return button;
}

// The left-pointing twin of create_right_arrow_button().
inline rglWidget_base *create_left_arrow_button(rglContainer_widget *parent, float a2, float a3, float x,
                                                float a5, float z)
{
    rglWidget_base *button;
    {
        button = create_new_button(parent, rglString(""), a2, a3, x, rglString("left_arrow"),
                                   rglString("left_arrow_down"), a5, z, 0.085f);
    }
    rglMesh *mesh;
    {
        rglString hl("left_arrow_hl");
        mesh = rgl_rm.get_mesh(hl)->create_copy();
    }
    mesh->scale_vertices(x / z);
    button->set_raw_mesh((rglWidget_mesh_kind)5, mesh);
    return button;
}

// A horizontal rglSlider_widget carrying `text`, configured by the shared text-settings parser,
// sized 0.25 * layout_size.x wide by 0.03 * layout_size.x high, with the "slider_hor" and
// "handle_hor" mesh copies (scaled by layout_size.x when it is not 1.0) as its raw meshes, added
// to `parent`.
inline rglVec3 slider_hor_scale(float s)
{
    rglVec3 r;
    r.x = s;
    r.y = s;
    r.z = s;
    return r;
}

inline rglSlider_widget *create_slider_hor(rglContainer_widget *parent, const rglString &text)
{
    rglSlider_widget *slider = new rglSlider_widget();
    widget_apply_text_settings(slider, text);
    float w = slider->layout_size.x;
    // Slot cast keeps the set_size() call a plain indirect call (the original loaded the slot and
    // called through it rather than devirtualising).
    typedef void (*set_size_fn)(rglWidget_base *, const rglVec2 &);
    ((set_size_fn *)(*(void ***)slider))[0xf0 / sizeof(void *)](slider, rglVec2{0.25f * w, 0.03f * w});
    rglMesh *mesh = rgl_rm.get_mesh(rglString("slider_hor"))->create_copy();
    rglMesh *handle = rgl_rm.get_mesh(rglString("handle_hor"))->create_copy();
    if (w != 1.0f)
    {
        mesh->scale_vertices(slider_hor_scale(w), false, 1.0f);
        handle->scale_vertices(slider_hor_scale(w), false, 1.0f);
    }
    slider->set_raw_mesh(RGL_WIDGET_MESH_0, mesh);
    slider->set_raw_mesh(RGL_WIDGET_MESH_4, handle);
    // Slot cast keeps the container call a plain indirect call (add_child is defined inline above,
    // so a direct call would get devirtualised).
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    ((add_child_fn *)(*(void ***)parent))[0x1e8 / sizeof(void *)](parent, slider);
    return slider;
}

// An rglSimple_button increment ("button1") control at (a, b) sized c square, carrying `text`
// (positioned at 0.25 * c and text-sized 0.6 * c), with the "button1_up/down/hl" mesh copies, added
// to `parent`.
inline rglSimple_button *widget_create_increment_button(rglContainer_widget *parent, const rglString &text,
                                                        const float &a, const float &b, const float &c)
{
    rglSimple_button *button = new rglSimple_button();
    button->set_position(rglVec2{a, b});
    button->set_size(rglVec2{c, c});
    // Slot casts keep the set_mesh() calls plain indirect calls (set_mesh is defined inline above,
    // so a direct call would get inlined); the slot is cached in each scope before the mesh name is
    // built, exactly where the original loads it.
    typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
    {
        set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)button))[0x120 / sizeof(void *)];
        rglString up("button1_up");
        set_mesh(button, (rglWidget_mesh_kind)4, rgl_rm.get_mesh(up)->create_copy());
    }
    {
        set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)button))[0x120 / sizeof(void *)];
        rglString down("button1_down");
        set_mesh(button, (rglWidget_mesh_kind)3, rgl_rm.get_mesh(down)->create_copy());
    }
    {
        set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)button))[0x120 / sizeof(void *)];
        rglString hl("button1_hl");
        set_mesh(button, (rglWidget_mesh_kind)5, rgl_rm.get_mesh(hl)->create_copy());
    }
    button->set_text_flags((unsigned int)0x10);
    button->set_text_position(rglVec2{0.0f, 0.25f * c});
    button->set_text_size(rglVec2{0.6f * c, 0.6f * c});
    // Slot cast keeps the set_text() call a plain indirect call (the original called through the
    // vtable slot rather than devirtualising).
    typedef void (*set_text_fn)(rglWidget_base *, const rglString &);
    ((set_text_fn *)(*(void ***)button))[0x198 / sizeof(void *)](button, text);
    // Slot cast keeps the container call a plain indirect call (add_child is defined inline above,
    // so a direct call would get devirtualised).
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    ((add_child_fn *)(*(void ***)parent))[0x1e8 / sizeof(void *)](parent, button);
    return button;
}

#endif