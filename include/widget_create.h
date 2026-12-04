// Free widget-creation helpers shared by the window activate() code.

#ifndef WBRE_WIDGET_CREATE_H
#define WBRE_WIDGET_CREATE_H

#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_widget.h"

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
// argument setup; the logic is identical to the original.
inline rglWidget_base *create_short_button(rglContainer_widget *parent, const rglString &text, float a,
                                           float b, float c)
{
    rglString down("short_button_down");
    rglString up("short_button");
    return create_new_button(parent, text, a, b, c, up, down, 3.0f, 0.072f, 0.085f);
}

// WBRE_EQUIV _Z20create_medium_buttonP19rglContainer_widgetRK9rglStringfff: same codegen difference as
// create_short_button() above.
inline rglWidget_base *create_medium_button(rglContainer_widget *parent, const rglString &text, float a,
                                            float b, float c)
{
    rglString down("medium_button_down");
    rglString up("medium_button");
    return create_new_button(parent, text, a, b, c, up, down, 3.7f, 0.072f, 0.085f);
}

#endif