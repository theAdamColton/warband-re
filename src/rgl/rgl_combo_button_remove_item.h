// Out-of-line inline definition of rglCombo_button::remove_item.

#ifndef WBRE_RGL_COMBO_BUTTON_REMOVE_ITEM_H
#define WBRE_RGL_COMBO_BUTTON_REMOVE_ITEM_H

#include "rgl_combo_button.h"
#include "rgl_string.h"

inline void rglCombo_button::remove_item(int const &index)
{
    items.erase(items.begin() + index);
    f_300--;
    int last = f_300 - 1;
    if (last < value_i)
        last = value_i;
    set_value_i(last);
}

#endif
