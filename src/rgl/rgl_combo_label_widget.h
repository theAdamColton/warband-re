// rglCombo_label_widget: a combo label UI widget.

#ifndef WBRE_RGL_COMBO_LABEL_WIDGET_H
#define WBRE_RGL_COMBO_LABEL_WIDGET_H

#include <vector>

#include "rgl_container_widget.h"
#include "rgl_widget.h"

class rglCombo_label_widget : public rglContainer_widget
{
  public:
    ~rglCombo_label_widget() {}

    // noinline base: widget_create_combo_label() makes a plain out-of-line call to the
    // container constructor and stores the combo-label vtable after it, like the target.
    rglCombo_label_widget(const rglString &name) : rglContainer_widget(name) {}

    // WBRE_EQUIV _ZN21rglCombo_label_widget11set_value_iEi: same clamp/branch logic; target carries a stack canary and 0x18 frame plus block-reordered bounds checks (97B vs 142B), ours keeps value_i/store order identical
    virtual void set_value_i(int v) __attribute__((noinline))
    {
        if (v < f_300)
        {
            if (v >= f_2fc)
            {
                // keep v
            }
            else
            {
                int wrapped = f_300 - 1;
                if (f_2fc > wrapped)
                    return;
                v = wrapped;
            }
        }
        else
        {
            if (f_300 <= f_2fc)
                return;
            v = f_2fc;
        }
        value_i = v;
        m_label->set_text(m_items[v]);
    }

    virtual bool handle_event(rglWindow_event e);

    void create_controls();

    virtual int get_type()
    {
        return 0xe;
    }
    virtual void add_item(const rglString &text)
    {
        int count = rgl_get_num_chars(text);
        float size = 0.02f;
        float width = (float)count * 0.02f * 0.39f;
        if (width > 0.21f)
            size = (0.21f / width) * 0.02f;
        if (text_size.x > size)
            set_text_size(rglVec2{size, size});
        m_items.emplace_back(text);
        f_300++;
        if (m_items.size() == 1)
            set_value_i(0);
    }
    virtual void insert_item(const rglString &text, int const &index)
    {
        int count = rgl_get_num_chars(text);
        float size = 0.02f;
        float width = (float)count * 0.02f * 0.39f;
        if (width > 0.21f)
            size = (0.21f / width) * 0.02f;
        if (text_size.x > size)
            set_text_size(rglVec2{size, size});
        m_items.insert(m_items.begin() + index, text);
        f_300++;
        if (m_items.size() == 1)
            set_value_i(0);
    }
    virtual void clear_items()
    {
        m_items.clear();
        f_300 = 0;
        value_i = 0;
    }

  private:
    // Reconstructed out of line (see rgl_combo_label_widget.cpp); the original
    // defines it in the same translation unit as create_controls().
    rglWidget_base *create_combo_label_button(rglContainer_widget *, bool const &, float const &,
                                              float const &, rglVec2 const &);

  public:
    char pad_3cc[0x3d0 - 0x3cc];    // 0x3c8
    rglWidget_base *m_left;         // 0x3d0
    rglWidget_base *m_right;        // 0x3d8
    rglWidget_base *m_label;        // 0x3e0
    std::vector<rglString> m_items; // 0x3e8
    bool m_400;                     // 0x400
};

#endif
