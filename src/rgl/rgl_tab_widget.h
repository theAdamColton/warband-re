// rglTab_widget: a tab-container UI widget.

#ifndef WBRE_RGL_TAB_WIDGET_H
#define WBRE_RGL_TAB_WIDGET_H

#include <vector>

#include "rgl_container_widget.h"
#include "rgl_tab_control_widget.h"

rglTab_control_widget *create_tab_item(rglContainer_widget *parent, const rglString &text, bool selected,
                                       float x, float y, float z, int index);

class rglTab_widget : public rglContainer_widget
{
  public:
    ~rglTab_widget() {}

    // WBRE_EQUIV _ZN13rglTab_widget6renderEP17rglRender_contextRfRK7rglVec2S5_: same two-pass
    // child rendering around the selected widget; GCC only differs in unsigned loop-compare operand
    // order, FP compare polarity, and hot/cold basic-block placement (ours 935 vs target 983 bytes).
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
            if (bmax[i] > w)
                bmax[i] = w;
        }
        for (size_t i = 0; i < m_items.size(); i++)
        {
            rglTab_control_widget *item = m_items[i];
            if (!item->f_31c)
                continue;
            if (item->position.x + item->size_min.x > b.x)
                continue;
            if (item->position.y + item->size_min.y > b.y)
                continue;
            if (a.x > item->position.x + item->layout_size.x)
                continue;
            if (a.y > item->position.y + item->layout_size.y)
                continue;
            float t = time;
            item->render(ctx, t, amin, bmax);
            if (t > result)
                result = t;
        }
        rglWidget_base *selected = m_selected;
        if (!(selected->position.x + selected->size_min.x > b.x) &&
            !(selected->position.y + selected->size_min.y > b.y) &&
            !(a.x > selected->position.x + selected->layout_size.x) &&
            !(a.y > selected->position.y + selected->layout_size.y))
        {
            float t = time;
            selected->render(ctx, t, amin, bmax);
            if (t > result)
                result = t;
        }
        for (size_t i = 0; i < m_items.size(); i++)
        {
            rglTab_control_widget *item = m_items[i];
            if (item->f_31c)
                continue;
            if (item->position.x + item->size_min.x > b.x)
                continue;
            if (item->position.y + item->size_min.y > b.y)
                continue;
            if (a.x > item->position.x + item->layout_size.x)
                continue;
            if (a.y > item->position.y + item->layout_size.y)
                continue;
            float t = time;
            item->render(ctx, t, amin, bmax);
            if (t > result)
                result = t;
        }
        time = result;
    }
    // Declared before handle_event so get_type is the class's key function: the vtable is then
    // emitted only where get_type is defined, keeping the weak inline members (add_item and the
    // inherited add_child) out of the handle_event TU (there they would match the target byte for
    // byte, which the gate rejects while their equivalence markers stand).
    virtual int get_type();
    virtual bool handle_event(rglWindow_event e);
    // WBRE_EQUIV _ZN13rglTab_widget8add_itemERK9rglStringi: same vector push_back, but with the
    // header compiled on its own GCC leaves _M_emplace_back_aux out of line (and spills the new
    // item to a canaried stack slot) instead of inlining it as the original TU did.
    virtual void add_item(const rglString &text, int index)
    {
        m_index = index;
        rglTab_control_widget *item = create_tab_item(this, text, m_selected_index == index,
                                                      (float)m_items.size() * m_spacing, 0.0f, 0.025f, index);
        m_items.push_back(item);
    }

  private:
    char pad_3cc[0x3d0 - 0x3cc];                  // 0x3cc
    rglWidget_base *m_selected;                   // 0x3d0
    std::vector<rglTab_control_widget *> m_items; // 0x3d8
    int m_selected_index;                         // 0x3f0
    int m_index;                                  // 0x3f4
    float m_spacing;                              // 0x3f8
};

#endif
