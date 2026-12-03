// rglInventory_slot_widget: inventory slot UI widget.

#ifndef WBRE_RGL_INVENTORY_SLOT_WIDGET_H
#define WBRE_RGL_INVENTORY_SLOT_WIDGET_H

#include "rgl_widget.h"

class rglInventory_slot_widget : public rglWidget_base
{
  public:
    ~rglInventory_slot_widget() {}

    virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b)
    {
        if (flags & 1)
            return;
        float py = position.y;
        float t = time;
        float px = position.x;
        rglMatrix_frame frame;
        frame.identity();
        frame.o.x = px;
        frame.o.y = py;
        frame.o.z = t;
        for (int i = 0; i < 10; i++)
        {
            if (!meshes[i] || !mesh_flags[i])
                continue;
            time += 1.0f;
            frame.o.z = time + f_310;
            meshes[i]->render(ctx, frame);
        }
    }

    bool handle_event(rglWindow_event e)
    {
        bool result = false;
        if (e == (rglWindow_event)0x10)
        {
            add_event((rglWindow_event)0x10000);
            result = true;
        }
        if (rglWidget_base::handle_event(e))
            result = true;
        return result;
    }
};

#endif
