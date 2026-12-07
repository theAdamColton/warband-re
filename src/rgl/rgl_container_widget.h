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
    // noinline: callers (e.g. widget_create_root_window) make a plain out-of-line call to this
    // constructor in the original binary.
    __attribute__((noinline)) rglContainer_widget(const rglString &name)
    {
        m_318 = name;
        f_3c8 = 0.0f;
    }

    virtual ~rglContainer_widget()
    {
        for (std::vector<rglWidget_base *>::iterator it = m_children.begin(); it != m_children.end(); ++it)
            if (*it)
                delete *it;
        m_children.clear();
    }

    // Defined at the end of rgl_scrollable_widget.h, so that GCC keeps the update_child() calls
    // below plain virtual calls (the original TU had rglScrollable_widget's override in view).
    virtual void update_child(rglWidget_base *child);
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
    // noinline: the original kept every `->add_child()` call a plain virtual call (its body is
    // visible in the header, so without this GCC speculatively devirtualises and inlines it).
    // WBRE_EQUIV _ZN19rglContainer_widget9add_childEP14rglWidget_base: same semantics, but
    // with update_child's body visible GCC speculatively inlines it instead of the original
    // plain indirect call (the real TU had derived update_child overrides out of view).
    virtual void add_child(rglWidget_base *child) __attribute__((noinline))
    {
        m_children.push_back(child);
        child->parent = this;
        update_child(child);
    }
    virtual void insert_child(rglWidget_base *child, const int &index)
    {
        m_children.insert(m_children.begin() + index, child);
        child->parent = this;
        update_child(child);
    }
    // WBRE_EQUIV _ZN19rglContainer_widget12remove_childEP14rglWidget_baseRKb: identical logic (linear
    // search, optional delete, vector erase); GCC emits the erase tail compare with swapped operands
    // (cmp rsi,r9 vs cmp r9,rsi) and a shorter jmp to the shared ret block.
    virtual void remove_child(rglWidget_base *child, const bool &flag)
    {
        for (size_t i = 0; i < m_children.size(); i++)
        {
            if (m_children[i] == child)
            {
                if (flag && child)
                    delete child;
                m_children.erase(m_children.begin() + i);
                return;
            }
        }
    }
    virtual bool is_over_widget(const rglWidget_base *child, const rglVec2 &pos);

    // WBRE_EQUIV _ZN19rglContainer_widget6renderEP17rglRender_contextRfRK7rglVec2S5_: same logic;
    // GCC swaps the callee-saved registers holding a and time, schedules the child-render
    // max into the loop body differently, and lays the loop-exit store block out before rather
    // than after the child-call block (438 vs 436 bytes).
    __attribute__((noinline)) virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a,
                                                  const rglVec2 &b)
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

// Shared container event dispatch (a static helper in the original's TU); defined in
// rgl_container_widget.cpp, also called by rglTable_widget::handle_event.
char rgl_container_dispatch_event(rglContainer_widget *self, rglWindow_event e);
// Bool-typed alias of the same helper, defined out of line in
// rgl_scrollable_widget.cpp: rglContainer_widget::handle_event's tail-jump
// thunk needs the call's result passed through unconverted, which only a
// bool-typed callee allows.
bool rgl_container_dispatch_event_bool(rglContainer_widget *self, rglWindow_event e);

#endif