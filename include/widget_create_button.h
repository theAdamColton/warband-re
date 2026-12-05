// Free widget-creation helpers (widget_create family, part four): the plain
// button. Kept out of widget_create.h so its own callers there keep the
// out-of-line call the original was compiled with.

#ifndef WBRE_WIDGET_CREATE_BUTTON_H
#define WBRE_WIDGET_CREATE_BUTTON_H

#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_simple_button.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_widget.h"

// An rglSimple_button at (a, b) sized c square, carrying `text` sized to fit
// between d and f, with the `up`/`down` mesh copies (scaled by c / e) as its
// raw meshes and an orange highlight colour, added to `parent`.
inline rglWidget_base *create_new_button(rglContainer_widget *parent, const rglString &text, float a, float b,
                                         float c, const rglString &up, const rglString &down, float d,
                                         float e, float f)
{
    float wide = d * c;
    rglSimple_button *button = new rglSimple_button();
    button->set_position(rglVec2{a, b});
    button->set_size(rglVec2{wide, c});
    float mesh_scale = c / e;
    rglMesh *mesh = rgl_rm.get_mesh(up)->create_copy();
    mesh->scale_vertices(mesh_scale);
    button->set_raw_mesh(RGL_WIDGET_MESH_4, mesh);
    mesh = rgl_rm.get_mesh(down)->create_copy();
    mesh->scale_vertices(mesh_scale);
    button->set_raw_mesh((rglWidget_mesh_kind)3, mesh);
    button->set_highlight_text_color(0xff007700u);

    float size = c * 0.65f;
    int count = rgl_get_num_chars(text);
    float width = (float)count * size * 0.39f;
    float room = d * c - (f * c) / e;
    if (room < width)
        size = size * (room / width);
    // Slot cast keeps the set_text_size() call a plain indirect call.
    typedef void (*set_text_size_fn)(rglWidget_base *, rglVec2 const &);
    ((set_text_size_fn *)(*(void ***)button))[0x100 / sizeof(void *)](button, rglVec2{size, size});
    rglVec2 text_pos;
    text_pos.x = 0.0f;
    text_pos.y = c * 0.5f - size * 0.3f;
    button->set_text_position(text_pos);
    // Slot cast keeps the set_text() call a plain indirect call (the widget's
    // dynamic type is known here, so a direct call would devirtualise it).
    typedef double (*set_text_fn)(rglWidget_base *, rglString const &);
    ((set_text_fn *)(*(void ***)button))[0x198 / sizeof(void *)](button, text);
    parent->add_child(button);
    return button;
}

#endif