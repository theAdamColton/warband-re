// rglInventory_menu_widget: an inventory menu container widget that flags a
// menu event (0x10) and forwards everything to its container base.

#ifndef WBRE_RGL_INVENTORY_MENU_WIDGET_H
#define WBRE_RGL_INVENTORY_MENU_WIDGET_H

#include "rgl_container_widget.h"

class rglInventory_menu_widget : public rglContainer_widget
{
  public:
    virtual ~rglInventory_menu_widget() {}

    virtual bool handle_event(rglWindow_event e)
    {
        bool result = false;
        if (e == (rglWindow_event)0x10)
        {
            add_event((rglWindow_event)0x10000);
            result = true;
        }
        if (rglContainer_widget::handle_event(e))
            result = true;
        return result;
    }
};

#endif
