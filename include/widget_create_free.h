// Free widget-creation helpers (widget_create family, part two): the progress
// bar, the number-box arrows, the scrollable container and the plain image
// widget.

#ifndef WBRE_WIDGET_CREATE_FREE_H
#define WBRE_WIDGET_CREATE_FREE_H

#include "../src/rgl/rgl_camera.h"
#include "../src/rgl/rgl_combo_label_widget.h"
#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_progressbar_widget.h"
#include "../src/rgl/rgl_render_context.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_scrollable_widget.h"
#include "../src/rgl/rgl_simple_button.h"
#include "../src/rgl/rgl_widget.h"

#include "language_manager.h"
#include "widget_create.h"

// A progress bar at (x, y) sized (w, h): the "progressbar" mesh copy scaled
// by (w / 0.642, h / 0.02, 1) plus the raw "progressbar_handle" mesh as its
// handle, added to `parent`.
inline rglWidget_base *create_progressbar(rglContainer_widget *parent, float x, float y, float w, float h)
{
    rglProgressbar_widget *bar = new rglProgressbar_widget;
    bar->m_handle_axis = 0;
    bar->value_f = 0.01f;
    bar->m_dirty = true;
    bar->m_scale.x = 1.0f;
    bar->m_scale.y = 1.0f;
    bar->m_scale.z = 1.0f;
    bar->m_handle_mesh = 0;
    bar->set_position(rglVec2{x, y});
    rglVec3 scale;
    scale.x = w / 0.642f;
    scale.y = h / 0.02f;
    scale.z = 1.0f;
    bar->set_size(rglVec2{w, h});
    bar->m_f318 = h / 0.02f * 0.31f;
    rglMesh *mesh = rgl_rm.get_mesh(rglString("progressbar"))->create_copy();
    mesh->scale_vertices(scale, false, 1.0f);
    bar->m_handle_mesh = rgl_rm.get_mesh(rglString("progressbar_handle"));
    bar->m_scale = scale;
    bar->set_raw_mesh(RGL_WIDGET_MESH_0, mesh);
    // Slot cast keeps the container call a plain indirect call (add_child is
    // defined inline above, so a direct call would get devirtualised).
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    ((add_child_fn *)(*(void ***)parent))[0x1e8 / sizeof(void *)](parent, bar);
    return bar;
}

// The up/down arrow pair of a number box: an rglSimple_button at (a, up ? 0.7 * b : 0) sized
// (0.6 * b) square, using the "small_arrow" mesh set, added to `parent`.
// WBRE_WIP _Z31widget_create_number_box_buttonP19rglContainer_widgetRKbRKfS4_: fully reconstructed —
// same statements, calls, field offsets and virtual slots, ours 640B like the target; only GCC 5.4's
// codegen differs (the set_size block schedules the 0.6 constant load before the slot load in the
// target, the target's cold (parent == 0) path keeps the vtable + set_size slot indirection while
// ours devirtualizes the slot, and the exception landing pads come out delete/string swapped), and
// Unicorn EQUIV cannot verify it either: our vtable-slot set_mesh() call makes the equiv runner step
// into the target's 110B weak set_mesh body (recording its inner rglMesh::rescale_mesh_2d call) while
// the target traps set_mesh itself — the reference create_custom_size_button in include/widget_create.h
// shows the identical equiv artifact, so no source phrasing verified here can pass the fresh-seed fuzz.
inline rglWidget_base *widget_create_number_box_button(rglContainer_widget *parent, bool const &up,
                                                       float const &a, float const &b)
{
    rglSimple_button *button = new rglSimple_button;
    float y = up ? 0.7f * b : 0.0f;
    rglWidget_base *btn_parent = button->parent;
    button->local_position.x = a;
    button->local_position.y = y;
    if (btn_parent != 0)
    {
        // Slot cast: keeps the update_child() call a plain indirect call (no speculative
        // devirtualization of the base's empty body).
        typedef void (*update_child_fn)(rglWidget_base *, rglWidget_base *);
        ((update_child_fn *)(*(void ***)btn_parent))[0xe0 / sizeof(void *)](btn_parent, button);
        button->update_children();
    }
    else
        button->position = button->local_position;
    button->set_size(rglVec2{0.6f * b, 0.6f * b});
    // Slot casts keep the set_mesh() calls plain indirect calls (set_mesh is defined inline
    // above, so a direct call would get inlined); the slot is cached in each scope before the
    // mesh name is built, exactly where the original loads it.
    typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
    {
        set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)button))[0x120 / sizeof(void *)];
        rglString name(up ? "small_arrow_up" : "small_arrow_down");
        set_mesh(button, (rglWidget_mesh_kind)4, rgl_rm.get_mesh(name)->create_copy());
    }
    {
        set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)button))[0x120 / sizeof(void *)];
        rglString name(up ? "small_arrow_up_clicked" : "small_arrow_down_clicked");
        set_mesh(button, (rglWidget_mesh_kind)3, rgl_rm.get_mesh(name)->create_copy());
    }
    {
        set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)button))[0x120 / sizeof(void *)];
        rglString name(up ? "small_arrow_up_hl" : "small_arrow_down_hl");
        set_mesh(button, (rglWidget_mesh_kind)5, rgl_rm.get_mesh(name)->create_copy());
    }
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    ((add_child_fn *)(*(void ***)parent))[0x1e8 / sizeof(void *)](parent, button);
    return button;
}

// A scrollable replacement for `parent` keyed by `name`: a fresh rglScrollable_widget (0x848
// bytes) named parent->m_318 + "_s", with its own render context (0x3d0) and orthographic camera
// (0x6f0, identity frame, left/right/top/bottom = -1/1/1/-1, near 1, far 1000); `scrollbar`
// becomes the vertical scrollbar slot when non-null. The old `parent` becomes the board (f_830)
// and a child of the new widget, and the widget takes `name` as its text settings.
inline rglScrollable_widget *create_scrollable_widget(rglContainer_widget *parent, rglString const &name,
                                                      rglScrollbar_widget *scrollbar)
{
    rglScrollable_widget *widget;
    {
        rglString suffix("_s");
        rglString widget_name = parent->m_318 + suffix;
        widget = new rglScrollable_widget(widget_name);
        rglCamera *cam = reinterpret_cast<rglCamera *>(reinterpret_cast<char *>(widget) + 0x6f0);
        cam->frame.identity();
        cam->perspective = 1;
        cam->left_handed = 0;
        cam->left = -1.0f;
        cam->right = 1.0f;
        cam->bottom = -1.0f;
        cam->top = 1.0f;
        cam->nearz = 1.0f;
        cam->farz = 1000.0f;
        cam->compute_clip_planes();
        widget->f_818[0] = nullptr;
        widget->f_818[1] = nullptr;
        widget->f_830 = nullptr;
        widget->f_828[0] = 0;
        widget->f_828[1] = 0;
        widget->f_838 = rglVec2{0.0f, 0.0f};
        widget->f_840 = rglVec2{0.0f, 0.0f};
    }
    if (scrollbar != nullptr)
        widget->f_818[1] = scrollbar;
    widget->f_830 = parent;
    // Slot cast keeps the container call a plain indirect call (add_child is defined inline in
    // the header, so a direct call would get devirtualised).
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    ((add_child_fn *)(*(void ***)widget))[0x1e8 / sizeof(void *)](widget, parent);
    widget_apply_text_settings(widget, name);
    return widget;
}

// A scrollable replacement for `parent`: a fresh rglScrollable_widget (0x848 bytes) named
// parent->m_318 + "_s", with its own render context (0x3d0) and orthographic camera (0x6f0,
// identity frame, left/right/top/bottom = -1/1/1/-1, near 1, far 1000), no scrollbars or board
// yet; `scrollbar` becomes the vertical scrollbar slot when non-null. The old `parent` becomes
// the board (f_830) and a child of the new widget, then the widget takes `pos`/`size`.
inline rglScrollable_widget *create_scrollable_widget(rglContainer_widget *parent, rglVec2 const &pos,
                                                      rglVec2 const &size, rglScrollbar_widget *scrollbar)
{
    rglScrollable_widget *widget;
    {
        rglString suffix("_s");
        rglString name = parent->m_318 + suffix;
        widget = new rglScrollable_widget(name);
        rglCamera *cam = reinterpret_cast<rglCamera *>(reinterpret_cast<char *>(widget) + 0x6f0);
        cam->frame.identity();
        cam->perspective = 1;
        cam->left_handed = 0;
        cam->left = -1.0f;
        cam->right = 1.0f;
        cam->bottom = -1.0f;
        cam->top = 1.0f;
        cam->nearz = 1.0f;
        cam->farz = 1000.0f;
        cam->compute_clip_planes();
        widget->f_818[0] = nullptr;
        widget->f_818[1] = nullptr;
        widget->f_830 = nullptr;
        widget->f_828[0] = 0;
        widget->f_828[1] = 0;
        widget->f_838 = rglVec2{0.0f, 0.0f};
        widget->f_840 = rglVec2{0.0f, 0.0f};
    }
    if (scrollbar != nullptr)
        widget->f_818[1] = scrollbar;
    widget->f_830 = parent;
    // Slot cast keeps the container call a plain indirect call (add_child is defined inline in
    // the header, so a direct call would get devirtualised).
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    ((add_child_fn *)(*(void ***)widget))[0x1e8 / sizeof(void *)](widget, parent);
    widget->local_position = pos;
    if (widget->parent != nullptr)
        widget->parent->update_child(widget);
    else
        widget->position = widget->local_position;
    widget->update_children();
    // Slot cast keeps the set_size() call a plain indirect call.
    typedef void (*set_size_fn)(rglWidget_base *, rglVec2 const &);
    ((set_size_fn *)(*(void ***)widget))[0xf0 / sizeof(void *)](widget, size);
    widget->update_sliders();
    return widget;
}

// WBRE_WIP _Z25widget_create_combo_labelP19rglContainer_widgetRK9rglStringRKfS5_S5_: fully reconstructed - identical calls, stores and control flow (the (-1,-1,0) ini branch builds parent->m_318 + "_" + name and calls the shared text-settings helper; the else branch positions/re-parents, runs update_children and set_text_size(f3,f3); the tail sizes the widget from text_size*50 and adds it to parent), only GCC codegen differs (target keeps parent in rbp and f3 in r12, ours swaps them and caches the set_text_size stack slot in rbp; the 50/0.04 constant loads and the x50/y50 multiplies are scheduled the other way round with commuted operands; the cold string block and EH landing pads pack into 740B vs the target's 761B). Unicorn EQUIV cannot verify it: the ini branch calls widget_apply_text_settings, whose body is the original TU's local static helper at 0xebb570 (3472B, unnamed in the target so the equiv runner cannot resolve the relocation), so every fuzz run ERRORs on the unresolved relocation before executing.
// A combo label at (f1, f2) sized (f3, f3) of text: when (f1, f2, f3) is (-1, -1, 0) the text
// settings are read from the ini table via the shared text-settings helper with the key
// parent->m_318 + "_" + name; otherwise the widget is positioned at (f1, f2) (re-parented through
// update_child when it already has a parent) and given the (f3, f3) text size. The widget is sized
// (50 * text_size.x * 0.04 * 8.2, 0.04 * (text_size.y * 50)), its controls are built and it is
// added to `parent`.
inline rglWidget_base *widget_create_combo_label(rglContainer_widget *parent, rglString const &name,
                                                 float const &f1, float const &f2, float const &f3)
{
    rglCombo_label_widget *widget = new rglCombo_label_widget(name);
    widget->m_label = nullptr;
    widget->m_left = nullptr;
    widget->m_right = nullptr;
    widget->f_2fc = 0;
    widget->f_300 = 0;
    widget->m_400 = true;
    if (f1 == -1.0f && f2 == -1.0f && f3 == 0.0f)
    {
        rglString underscore("_");
        rglString prefixed = parent->m_318 + underscore;
        widget_apply_text_settings(widget, prefixed + name);
    }
    else
    {
        widget->local_position.x = f1;
        widget->local_position.y = f2;
        if (widget->parent != nullptr)
            widget->parent->update_child(widget);
        else
            widget->position = widget->local_position;
        // Slot casts keep the virtual calls plain indirect calls.
        typedef void (*update_children_fn)(rglWidget_base *);
        ((update_children_fn *)(*(void ***)widget))[0xe8 / sizeof(void *)](widget);
        typedef void (*set_text_size_fn)(rglWidget_base *, rglVec2 const &);
        ((set_text_size_fn *)(*(void ***)widget))[0x100 / sizeof(void *)](widget, rglVec2{f3, f3});
    }
    // text_size is protected in rglWidget_base; read the two floats by offset (0x2d0/0x2d4).
    float x50 = 50.0f * *(float *)((char *)widget + 0x2d0);
    float y50 = *(float *)((char *)widget + 0x2d4) * 50.0f;
    widget->size.y = y50;
    widget->size.x = x50;
    typedef void (*set_size_fn)(rglWidget_base *, rglVec2 const &);
    ((set_size_fn *)(*(void ***)widget))[0xf0 / sizeof(void *)](widget,
                                                                rglVec2{x50 * 0.04f * 8.2f, 0.04f * y50});
    widget->create_controls();
    // Slot cast keeps the container call a plain indirect call.
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    ((add_child_fn *)(*(void ***)parent))[0x1e8 / sizeof(void *)](parent, widget);
    return widget;
}

// WBRE_WIP _Z32widget_create_transparent_buttonP19rglContainer_widgetRK9rglStringS3_RKfS5_S5_RKi: fully reconstructed - a transparent (text-only) rglSimple_button whose ini branch (f1,f2,f3)==(-1,-1,0) builds the key parent->m_318 + "_" + name and calls the shared text-settings helper, the else branch positions it at (f1,f2), sets text flags (unknown|0x200), highlight text colour 0xff007700 and text size (f3,f3); the text is looked up through language_manager.get_text when it begins with "ui_"; the widget is added to parent. Unicorn EQUIV cannot verify it: the ini branch calls widget_apply_text_settings, whose body is the original TU's local static helper at 0xebb570 (3472B, unnamed in the target so the equiv runner cannot resolve the relocation), so every fuzz run ERRORs on the unresolved relocation before executing; the residual delta is also codegen-only (the target devirtualises set_text_flags/set_highlight_text_color with a vtable-slot compare against the base address plus an inline fallback, ours devirtualises them to the inlined base bodies).
// A transparent (text-only) rglSimple_button: when (f1, f2, f3) is (-1, -1, 0) its text settings are
// read from the ini table with the key parent->m_318 + "_" + name; otherwise it is positioned at
// (f1, f2), given text flags (unknown | 0x200), highlight colour 0xff007700 and text size (f3, f3).
// `text` is shown as-is, or looked up through the language manager when it begins with "ui_".
inline rglSimple_button *widget_create_transparent_button(rglContainer_widget *parent, rglString const &name,
                                                          rglString const &text, float const &f1,
                                                          float const &f2, float const &f3,
                                                          int const &unknown)
{
    rglSimple_button *button = new rglSimple_button();
    if (f1 == -1.0f && f2 == -1.0f && f3 == 0.0f)
    {
        rglString underscore("_");
        rglString prefixed = parent->m_318 + underscore;
        widget_apply_text_settings(button, prefixed + name);
    }
    else
    {
        button->set_position(rglVec2{f1, f2});
        unsigned int flags = (unsigned int)unknown | 0x200u;
        button->set_text_flags(flags);
        unsigned int highlight = 0xff007700u;
        button->set_highlight_text_color(highlight);
        // Slot cast keeps the set_text_size() call a plain indirect call.
        typedef void (*set_text_size_fn)(rglWidget_base *, rglVec2 const &);
        ((set_text_size_fn *)(*(void ***)button))[0x100 / sizeof(void *)](button, rglVec2{f3, f3});
    }
    // Slot cast keeps the set_text() call a plain indirect call.
    typedef double (*set_text_fn)(rglWidget_base *, rglString const &);
    if (text.begins_with(rglString("ui_")))
        ((set_text_fn *)(*(void ***)button))[0x198 / sizeof(void *)](button, language_manager.get_text(text));
    else
        ((set_text_fn *)(*(void ***)button))[0x198 / sizeof(void *)](button, text);
    // Slot cast keeps the container call a plain indirect call.
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    ((add_child_fn *)(*(void ***)parent))[0x1e8 / sizeof(void *)](parent, button);
    return button;
}

// A bare rglWidget_base (0x318 bytes) displaying the `mesh_name` mesh copy: when
// (f1, f2, f3, f4) is (-1, -1, 0, 0) the text settings are read from the ini table
// with the key parent->m_318 + "_" + name; otherwise the widget is positioned at
// (f1, f2) and sized (f3, f4). The mesh copy becomes the widget's raw mesh when
// layout_size is zero, otherwise its mesh 0; the widget is added to `parent`.
inline rglWidget_base *widget_create_image(rglContainer_widget *parent, rglString const &name,
                                           rglString const &mesh_name, float const &f1, float const &f2,
                                           float const &f3, float const &f4)
{
    rglWidget_base *widget = new rglWidget_base();
    if (f1 == -1.0f && f2 == -1.0f && f3 == 0.0f && f4 == 0.0f)
    {
        rglString underscore("_");
        rglString prefixed = parent->m_318 + underscore;
        widget_apply_text_settings(widget, prefixed + name);
    }
    else
    {
        widget->set_position(rglVec2{f1, f2});
        // Slot cast keeps the set_size() call a plain indirect call.
        typedef void (*set_size_fn)(rglWidget_base *, rglVec2 const &);
        ((set_size_fn *)(*(void ***)widget))[0xf0 / sizeof(void *)](widget, rglVec2{f3, f4});
    }
    // The slot is cached before the mesh is built, exactly where the original loads it.
    typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
    set_mesh_fn set_mesh;
    if (widget->layout_size.x == 0.0f && widget->layout_size.y == 0.0f)
        set_mesh = ((set_mesh_fn *)(*(void ***)widget))[0x130 / sizeof(void *)];
    else
        set_mesh = ((set_mesh_fn *)(*(void ***)widget))[0x120 / sizeof(void *)];
    rglMesh *mesh = rgl_rm.get_mesh(mesh_name)->create_copy();
    set_mesh(widget, RGL_WIDGET_MESH_0, mesh);
    // Slot cast keeps the container call a plain indirect call.
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    ((add_child_fn *)(*(void ***)parent))[0x1e8 / sizeof(void *)](parent, widget);
    return widget;
}

// WBRE_WIP _Z16create_scrollbarP19rglContainer_widgetffff: fully reconstructed - same size (675B),
// call sequence, arguments, order, bindings and field offsets (six mesh-name temporaries built in
// target order, f_314 = 0.2942, six operator= assigns, six dtors, f_6a8 = 1, set_position,
// vtable-slot set_size(f3, f4), vtable-slot add_child); only the stack-slot layout differs (GCC lays
// the six rglString temporaries out ascending 0x10..0x330 where the target lays them descending
// 0x330..0x10, flipping the lea disp8/disp32 encodings and shifting the assignment/destructor/vec2
// offsets). Unicorn EQUIV cannot verify it: every fuzz run stops in the single straight-line target
// block at the first dereference of the operator-new pointer (the fuzzer's synthesized return is a
// random 64-bit value), and the coverage-guided cret#0=ptr mutation then dies on the vtable-slot
// call because a synthetic heap page only carries a vtable pointer when 0x10000-aligned, so every
// trial ERRORs with "insufficient coverage: only 1/14 target blocks executed" (8 distinct seed
// bases checked).
// A vertical rglScrollbar_widget (0x6c0 bytes) at (x, y) sized (w, h): the six mesh-name
// strings are built as temporaries, the handle length (f_314) is set to 0.2942 and the
// strings are assigned to the widget's begin/mid/end mesh names (slidebar_* on the slide,
// scrollbar_* on the bar), then the widget is positioned, sized and added to `parent`.
inline rglScrollbar_widget *create_scrollbar(rglContainer_widget *parent, float x, float y, float w, float h)
{
    rglScrollbar_widget *bar = new rglScrollbar_widget();
    {
        rglString dark_bar("scrollbar_new_dark");
        rglString mid_bar("scrollbar_new_mid");
        rglString light_bar("scrollbar_new_light");
        rglString dark_slide("slidebar_new_dark");
        rglString mid_slide("slidebar_new_mid");
        rglString light_slide("slidebar_new_light");
        bar->f_314 = 0.2942f;
        bar->f_318 = light_slide;
        bar->f_3b0 = mid_slide;
        bar->f_448 = dark_slide;
        bar->f_4e0 = light_bar;
        bar->f_578 = mid_bar;
        bar->f_610 = dark_bar;
    }
    bar->f_6a8 = 1;
    bar->set_position(rglVec2{x, y});
    // Slot cast keeps the set_size() call a plain indirect call.
    typedef void (*set_size_fn)(rglWidget_base *, rglVec2 const &);
    ((set_size_fn *)(*(void ***)bar))[0xf0 / sizeof(void *)](bar, rglVec2{w, h});
    // Slot cast keeps the container call a plain indirect call.
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    ((add_child_fn *)(*(void ***)parent))[0x1e8 / sizeof(void *)](parent, bar);
    return bar;
}

#endif