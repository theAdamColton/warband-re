// Presentation_container: embedded container for presentation widgets.

#ifndef WBRE_PRESENTATION_CONTAINER_H
#define WBRE_PRESENTATION_CONTAINER_H

#include <vector>

#include "../src/rgl/rgl_popup.h"
#include "../src/rgl/rgl_scrollable_widget.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_widget.h"

class Presentation_container
{
  public:
    void tick(float const &dt);
    void init(rglPopup *popup, int window_id, std::vector<Presentation_container *> *vec);

    void set_object_tooltip(int index, rglString &text)
    {
        if (m_0[index]->get_type() == 0 || m_0[index]->get_type() == 1 || m_0[index]->get_type() == 10 ||
            m_0[index]->get_type() == 6 || m_0[index]->get_type() == 7 || m_0[index]->get_type() == 4 ||
            m_0[index]->get_type() == 9)
        {
            m_0[index]->set_tooltip_text(text);
            return;
        }
        if (m_0[index]->get_type() == 8)
            ((rglScrollable_widget *)m_0[index])->f_830->m_children[0]->set_tooltip_text(text);
    }

    // WBRE_EQUIV _ZN22Presentation_container28set_object_container_overlayERKiS1_: original inlined a
    // devirtualized rglContainer_widget::remove_child but kept add_child a virtual call; our TU has
    // add_child's body visible (header inline) so GCC inlines it instead.
    void set_object_container_overlay(int const &index, int const &overlay)
    {
        bool flag = false;
        rglContainer_widget *container = (rglContainer_widget *)m_0[index]->parent;
        container->remove_child(m_0[index], flag);
        if (overlay < 0)
            m_38->add_child(m_0[index]);
        else
            ((rglScrollable_widget *)m_0[overlay])->f_830->add_child(m_0[index]);
    }

    rglWidget_base **m_0;      // 0x00
    void *m_8;                 // 0x08
    void *m_10;                // 0x10
    int m_18;                  // 0x18
    char pad_1c[4];            // 0x1c
    int m_20;                  // 0x20
    char pad_24[4];            // 0x24
    long m_28;                 // 0x28
    float m_30;                // 0x30
    char pad_34[4];            // 0x34
    rglContainer_widget *m_38; // 0x38
};

#endif
