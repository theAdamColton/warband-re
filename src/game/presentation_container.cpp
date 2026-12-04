#include "../../include/presentation_container.h"

#include <utility>

#include "../rgl/rgl_container_widget.h"
#include "../rgl/rgl_scrollable_widget.h"

extern template void std::vector<rglWidget_base *>::emplace_back<rglWidget_base *>(rglWidget_base *&&);

rglWidget_base *widget_create_number_box(rglContainer_widget *parent, rglString const &name, int const &a,
                                         int const &b, float const &f1, float const &f2, float const &f3,
                                         float const &f4, int const &unknown);

rglWidget_base *widget_create_combo_label(rglContainer_widget *parent, rglString const &name, float const &a,
                                          float const &b, float const &c);

// WBRE_EQUIV _ZN22Presentation_container21add_number_box_objectEii: target reuses one stack slot for the
// flags argument and the widget result and keeps the result in r13 across the string destructor; our GCC
// gives them separate slots (reloading from the frame), so only stack/register allocation and block layout differ.
int Presentation_container::add_number_box_object(int a, int b)
{
    rglWidget_base *widget;
    {
        int unknown = 0;
        float f4 = 0.02f;
        float f3 = 0.05f;
        float f2 = 0.0f;
        float f1 = 0.0f;

        if (m_40 < 0)
            widget = widget_create_number_box(m_38, "number_box", a, b, f1, f2, f3, f4, unknown);
        else
            widget = widget_create_number_box(((rglScrollable_widget *)m_0[m_40])->f_830, "number_box", a, b,
                                              f1, f2, f3, f4, unknown);
    }

    std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
    objects.emplace_back(std::move(widget));
    return (int)objects.size() - 1;
}

// WBRE_EQUIV _ZN22Presentation_container22add_combo_label_objectEv: like add_number_box_object, the target
// reuses the f3 stack slot for the emplace_back argument and keeps the widget result in r13 across the string
// destructor; our GCC gives them separate slots (reloading from the frame), so only slot/register allocation differs.
int Presentation_container::add_combo_label_object()
{
    float f1 = 0.0f;
    float f2 = 0.0f;
    float f3 = 0.02f;
    rglWidget_base *widget;

    if (m_40 < 0)
        widget = widget_create_combo_label(m_38, "combo_label", f1, f2, f3);
    else
        widget =
            widget_create_combo_label(((rglScrollable_widget *)m_0[m_40])->f_830, "combo_label", f1, f2, f3);

    std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
    objects.emplace_back(std::move(widget));
    return (int)objects.size() - 1;
}

rglWidget_base *widget_create_text_box_simple(rglContainer_widget *parent, rglString const &name,
                                              rglString const &text, float const &f1, float const &f2,
                                              float const &f3, float const &f4, int const &unknown);

// WBRE_EQUIV _ZN22Presentation_container26add_text_box_simple_objectEv: target reuses the `unknown`
// stack slot for the widget pointer before emplace_back and keeps it plus both empty-string temporaries
// in callee-saved registers (r15/r14/r13/r12); our GCC spills the widget and recomputes the slot
// addresses, so only stack slots and register allocation differ.
int Presentation_container::add_text_box_simple_object()
{
    int unknown = 0;
    float f4 = 0.02f;
    float f3 = 0.2f;
    float f2 = 0.0f;
    float f1 = 0.0f;
    rglWidget_base *widget;

    if (m_40 < 0)
        widget = widget_create_text_box_simple(m_38, "", "", f1, f2, f3, f4, unknown);
    else
        widget = widget_create_text_box_simple(((rglScrollable_widget *)m_0[m_40])->f_830, "", "", f1, f2, f3,
                                               f4, unknown);

    std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
    objects.emplace_back(std::move(widget));
    return (int)objects.size() - 1;
}
