// rglContainer_widget: a widget that owns child widgets and lays them out
// relative to its own position. These overrides being visible keeps calls
// through rglWidget_base polymorphic (no speculative devirtualization to the
// base's empty bodies).

#ifndef WBRE_RGL_CONTAINER_WIDGET_H
#define WBRE_RGL_CONTAINER_WIDGET_H

#include <vector>

#include "rgl_widget.h"

class rglContainer_widget : public rglWidget_base
{
  public:
    rglContainer_widget(const rglString &name);

    virtual ~rglContainer_widget()
    {
        for (std::vector<rglWidget_base *>::iterator it = m_children.begin(); it != m_children.end(); ++it)
            if (*it)
                delete *it;
        m_children.clear();
    }

    virtual void update_child(rglWidget_base *child)
    {
        float x = child->local_position.x + position.x;
        float y = child->local_position.y + position.y;
        child->position.x = x;
        child->position.y = y;
        child->update_children();
        if (flags & 0x100)
        {
            for (int i = 0; i < 2; i++)
            {
                float a = child->local_position[i] + child->layout_size[i];
                if (a > layout_size[i])
                    layout_size[i] = a;
                float b = child->local_position[i] + child->size_min[i];
                if (b < size_min[i])
                    size_min[i] = b;
            }
        }
    }
    // WBRE_EQUIV _ZN19rglContainer_widget15update_childrenEv: same loop, but with only this
    // header in view GCC speculatively inlines update_child (the original saw derived overrides,
    // e.g. rglScrollable_widget's, so the call stayed a plain virtual call)
    virtual void update_children()
    {
        for (std::vector<rglWidget_base *>::iterator it = m_children.begin(); it != m_children.end(); ++it)
            update_child(*it);
    }

    virtual void tick(float dt)
    {
        if (flags & 1)
            return;
        tick_tooltip();
        for (std::vector<rglWidget_base *>::iterator it = m_children.begin(); it != m_children.end(); ++it)
            (*it)->tick(dt);
    }

    virtual bool handle_event(rglWindow_event e);
    virtual void handle_tasks();

    virtual void clear_events()
    {
        for (std::vector<rglWidget_base *>::iterator it = m_children.begin(); it != m_children.end(); ++it)
            (*it)->clear_events();
    }

    virtual void clear_all()
    {
        for (std::vector<rglWidget_base *>::iterator it = m_children.begin(); it != m_children.end(); ++it)
            if (*it)
                delete *it;
        m_children.clear();
    }
    // WBRE_EQUIV _ZN19rglContainer_widget9add_childEP14rglWidget_base: same semantics, but
    // with update_child's body visible GCC speculatively inlines it instead of the original
    // plain indirect call (the real TU had derived update_child overrides out of view).
    virtual void add_child(rglWidget_base *child)
    {
        m_children.push_back(child);
        child->parent = this;
        update_child(child);
    }
    virtual void insert_child(rglWidget_base *child, const int &index);
    virtual void remove_child(rglWidget_base *child, const bool &flag);
    virtual bool is_over_widget(const rglWidget_base *child, const rglVec2 &pos);

    char pad_314[0x318 - 0x314];
    rglString m_318;                          // 0x318
    std::vector<rglWidget_base *> m_children; // 0x3b0
};

#endif
