// Out-of-line inline definition of rglCombo_button::add_item.

#ifndef WBRE_RGL_COMBO_BUTTON_ADD_ITEM_H
#define WBRE_RGL_COMBO_BUTTON_ADD_ITEM_H

#include <utility>

#include "rgl_combo_button.h"
#include "rgl_string.h"

inline void rglCombo_button::add_item(const rglString &text)
{
    int count = rgl_get_num_chars(text);
    float size = 0.02f;
    float width = (float)count * 0.02f * 0.39f;
    if (width > 0.21f)
        size = (0.21f / width) * 0.02f;
    if (m_font_size > size)
        set_text_size(rglVec2{size, size});
    items.emplace_back(std::move(const_cast<rglString &>(text)));
    f_300++;
    if (items.size() == 1)
        set_value_i(0);
}

#endif
