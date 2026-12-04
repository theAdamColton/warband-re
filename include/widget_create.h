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

#endif