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

    virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b);
    virtual bool handle_event(rglWindow_event e);
    virtual int get_type();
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
    char pad_3cc[0x3d8 - 0x3cc];
    std::vector<rglTab_control_widget *> m_items; // 0x3d8
    int m_selected_index;                         // 0x3f0
    int m_index;                                  // 0x3f4
    float m_spacing;                              // 0x3f8
};

#endif
