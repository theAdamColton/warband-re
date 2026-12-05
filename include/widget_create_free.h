// Free widget-creation helpers (widget_create family, part two): the progress
// bar, the number-box arrows, the scrollable container and the plain image
// widget.

#ifndef WBRE_WIDGET_CREATE_FREE_H
#define WBRE_WIDGET_CREATE_FREE_H

#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_progressbar_widget.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_simple_button.h"
#include "../src/rgl/rgl_widget.h"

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

#endif