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

    // WBRE_EQUIV _ZN19rglContainer_widget6renderEP17rglRender_contextRfRK7rglVec2S5_: same logic;
    // GCC swaps the callee-saved registers holding a and time, schedules the child-render
    // max into the loop body differently, and lays the loop-exit store block out before rather
    // than after the child-call block (438 vs 436 bytes).
    virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b)
    {
        if (flags & 1)
            return;
        time += f_3c8;
        rglWidget_base::render(ctx, time, a, b);
        float result = time;
        rglVec2 amin = a;
        rglVec2 bmax = b;
        for (int i = 0; i < 2; i++)
        {
            float p = position[i];
            float v = p + size_min[i];
            if (amin[i] < v)
                amin[i] = v;
            float w = p + layout_size[i];
            if (w < bmax[i])
                bmax[i] = w;
        }
        for (std::vector<rglWidget_base *>::iterator it = m_children.begin(); it != m_children.end(); ++it)
        {
            rglWidget_base *child = *it;
            if (child->position.x + child->size_min.x > b.x)
                continue;
            if (child->position.y + child->size_min.y > b.y)
                continue;
            if (a.x > child->position.x + child->layout_size.x)
                continue;
            if (a.y > child->position.y + child->layout_size.y)
                continue;
            float t = time;
            child->render(ctx, t, amin, bmax);
            if (t > result)
                result = t;
        }
        time = result;
    }

    char pad_314[0x318 - 0x314];
    rglString m_318;                          // 0x318
    std::vector<rglWidget_base *> m_children; // 0x3b0
    float f_3c8;                              // 0x3c8
};

#endif
