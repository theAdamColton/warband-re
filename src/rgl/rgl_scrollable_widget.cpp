// rglTable_row: out-of-line row styling.

#include "rgl_scrollable_widget.h"

#include "rgl_resource_manager.h"

namespace
{
// The original rglVec2 provides a two-argument constructor that initialises x
// then y (the attribute's two argument temporaries are the only place this
// observable ordering matters).
struct rglVec2_xy : rglVec2
{
    rglVec2_xy(float x_, float y_)
    {
        x = x_;
        y = y_;
    }
};
} // namespace

void rglTable_row::set_selected(bool const &selected)
{
    if (selected && meshes[3] == nullptr)
    {
        rglMesh *mesh = rgl_rm.get_mesh(rglString("white_plane"))->create_copy();
        if (!mesh->has_own_faces)
            mesh->ensure_local();
        for (size_t k = 0; k < mesh->face_corners.size(); ++k)
            mesh->face_corners[k].u0 = 0x55000000;
        mesh->f_2cc = true;
        mesh->rescale_mesh_2d(rglVec2_xy(0.0f, -text_size.y * 0.3f),
                              rglVec2_xy(layout_size.x, layout_size.y - text_size.y * 0.3f));
        set_raw_mesh((rglWidget_mesh_kind)3, mesh);
    }
    mesh_flags[3] = selected;
    if (selected)
        mesh_flags[5] = false;
    else
        mesh_flags[5] = f_3d0;
}

void rglTable_row::set_alternating_style(bool const &alternating)
{
    f_3d0 = alternating;
    if (alternating && meshes[5] == nullptr)
    {
        rglMesh *mesh = rgl_rm.get_mesh(rglString("white_plane"))->create_copy();
        if (!mesh->has_own_faces)
            mesh->ensure_local();
        for (size_t k = 0; k < mesh->face_corners.size(); ++k)
            mesh->face_corners[k].u0 = 0x22000000;
        mesh->f_2cc = true;
        mesh->rescale_mesh_2d(rglVec2_xy(0.0f, -text_size.y * 0.3f),
                              rglVec2_xy(layout_size.x, layout_size.y - text_size.y * 0.3f));
        set_raw_mesh((rglWidget_mesh_kind)5, mesh);
    }
    mesh_flags[5] = alternating;
}

// Bool-typed alias of rgl_container_dispatch_event (defined out of line here so
// rglContainer_widget::handle_event's thunk gets a rel32 tail-jump to it).
__attribute__((noinline)) bool rgl_container_dispatch_event_bool(rglContainer_widget *self, rglWindow_event e)
{
    return rgl_container_dispatch_event(self, e);
}
