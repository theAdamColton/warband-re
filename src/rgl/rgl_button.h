// rglButton_base: base class for UI buttons.

#ifndef WBRE_RGL_BUTTON_H
#define WBRE_RGL_BUTTON_H

#include "rgl_widget.h"

class rglButton_base : public rglWidget_base
{
  public:
    rglButton_base()
    {
        state_314 = 0;
        highlighted = false;
    }

    virtual ~rglButton_base() {}

    virtual bool mark_highlight() const
    {
        return true;
    }

    virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b)
    {
        if (state_314 != 0)
        {
            mesh_flags[4] = true;
            mesh_flags[5] = false;
            mesh_flags[3] = false;
        }
        else
        {
            mesh_flags[4] = false;
            mesh_flags[3] = true;
            mesh_flags[5] = false;
        }
        rglWidget_base::render(ctx, time, a, b);
    }

    virtual void hide()
    {
        highlighted = false;
        flags |= 1;
    }

    virtual void disable()
    {
        highlighted = false;
        flags |= 2;
    }

  protected:
    int state_314; // 0x314
};

#endif
