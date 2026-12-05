// Out-of-line inline definition of rglCombo_button::insert_item.

#ifndef WBRE_RGL_COMBO_BUTTON_INSERT_ITEM_H
#define WBRE_RGL_COMBO_BUTTON_INSERT_ITEM_H

#include "rgl_combo_button.h"
#include "rgl_string.h"

// WBRE_WIP _ZN15rglCombo_button11insert_itemERK9rglStringRKi: body is complete (same text sizing, the
// same rglString::insert at cbegin()+value, f_300++ and set_value_i(0) for a single item) but cannot be
// compared: the target calls the symbol-less local helper at 0xebaa60 (rgl_get_num_chars) and our
// out-of-line rgl_get_num_chars call has no name in the target, so the harness cannot relocate it;
// additionally our GCC inlines vector<rglString>::insert here (called once in this TU) instead of the
// target's out-of-line call.
inline void rglCombo_button::insert_item(const rglString &text, int const &value)
{
    int count = rgl_get_num_chars(text);
    float size = 0.02f;
    float width = (float)count * 0.02f * 0.39f;
    if (width > 0.21f)
        size = (0.21f / width) * 0.02f;
    if (text_size.x > size)
        set_text_size(rglVec2{size, size});
    items.insert(items.cbegin() + value, text);
    f_300++;
    if (items.size() == 1)
        set_value_i(0);
}

#endif