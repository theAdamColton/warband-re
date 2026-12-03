// rglTab_widget: a tab-container UI widget.

#ifndef WBRE_RGL_TAB_WIDGET_H
#define WBRE_RGL_TAB_WIDGET_H

#include "rgl_container_widget.h"

class rglTab_widget : public rglContainer_widget
{
  public:
    ~rglTab_widget()
    {
        if (f_3d8)
            ::operator delete(f_3d8);
    }

    virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b);
    virtual bool handle_event(rglWindow_event e);
    virtual int get_type();
    virtual void add_item(const rglString &text, int index);

  private:
    char pad_3c8[0x3d8 - 0x3c8];
    void *f_3d8; // 0x3d8
};

#endif
