// rglScene_widget: a widget that owns an rglRender_context.

#ifndef WBRE_RGL_SCENE_WIDGET_H
#define WBRE_RGL_SCENE_WIDGET_H

#include "rgl_render_context.h"
#include "rgl_widget.h"

class rglScene_widget : public rglWidget_base
{
  public:
    virtual ~rglScene_widget() {}
    virtual void tick(float dt) {}

  private:
    char pad_314[0x320 - 0x314];
    rglRender_context m_context; // 0x320
};

#endif
