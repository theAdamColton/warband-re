// rglInventory_slot_widget: inventory slot UI widget.

#ifndef WBRE_RGL_INVENTORY_SLOT_WIDGET_H
#define WBRE_RGL_INVENTORY_SLOT_WIDGET_H

#include "rgl_widget.h"

class rglInventory_slot_widget : public rglWidget_base
{
  public:
    ~rglInventory_slot_widget() {}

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
