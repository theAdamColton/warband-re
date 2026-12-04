#include "../../include/presentation_container.h"

#include <utility>

#include "../rgl/rgl_container_widget.h"
#include "../rgl/rgl_scrollable_widget.h"

extern template void std::vector<rglWidget_base *>::emplace_back<rglWidget_base *>(rglWidget_base *&&);

rglWidget_base *widget_create_number_box(rglContainer_widget *parent, rglString const &name, int const &a,
                                         int const &b, float const &f1, float const &f2, float const &f3,
                                         float const &f4, int const &unknown);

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
