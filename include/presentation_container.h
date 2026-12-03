// Presentation_container: embedded container for presentation widgets.

#ifndef WBRE_PRESENTATION_CONTAINER_H
#define WBRE_PRESENTATION_CONTAINER_H

#include "../src/rgl/rgl_scrollable_widget.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_widget.h"

class Presentation_container
{
  public:
    void tick(float const &dt);
    void init(void *popup, int window_id, void *vec);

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

    rglWidget_base **m_0; // 0x00
    void *m_8;            // 0x08
    void *m_10;           // 0x10
    int m_18;             // 0x18
    char pad_1c[4];       // 0x1c
    int m_20;             // 0x20
    char pad_24[4];       // 0x24
    long m_28;            // 0x28
    float m_30;           // 0x30
    char pad_34[4];       // 0x34
};

#endif
