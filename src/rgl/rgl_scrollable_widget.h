// rglScrollable_widget, rglTable_widget, rglScrollbar_widget: scrollable UI widgets.

#ifndef WBRE_RGL_SCROLLABLE_WIDGET_H
#define WBRE_RGL_SCROLLABLE_WIDGET_H

#include "rgl_container_widget.h"
#include "rgl_entity.h"

class rglScrollable_widget : public rglWidget_base
{
  public:
    virtual int get_type()
    {
        return 8;
    }

    void presentation_set_alpha(unsigned int alpha)
    {
        unsigned int a = alpha << 24;
        rglWidget_base *child = f_830->m_children.front();
        child->set_text_color((child->color & 0xffffff) | a);
        f_830->m_children.front()->update_text();
        f_820->meshes[0]->color = (meshes[0]->color & 0xffffff) | a;
        f_820->meshes[4]->color = (meshes[4]->color & 0xffffff) | a;
    }

  private:
    char pad_308[0x820 - 0x308];
    rglWidget_base *f_820; // 0x820
    char pad_828[2];
    rglContainer_widget *f_830; // 0x830
};

class rglTable_widget : public rglScrollable_widget
{
  public:
    virtual int get_type()
    {
        return 0xd;
    }
};

class rglScrollbar_widget : public rglWidget_base
{
  public:
    virtual int get_type()
    {
        return 0xf;
    }
};

#endif
