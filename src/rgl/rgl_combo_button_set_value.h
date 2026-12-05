// Out-of-line inline definition of rglCombo_button::set_value_i.

#ifndef WBRE_RGL_COMBO_BUTTON_SET_VALUE_H
#define WBRE_RGL_COMBO_BUTTON_SET_VALUE_H

#include "rgl_combo_button.h"
#include "rgl_string.h"

// WBRE_EQUIV _ZN15rglCombo_button11remove_itemERKi: same logic; with set_value_i's body visible GCC inlines it instead of the target's out-of-line virtual call
inline void rglCombo_button::remove_item(int const &index)
{
    items.erase(items.begin() + index);
    f_300--;
    int last = f_300 - 1;
    if (last < value_i)
        last = value_i;
    set_value_i(last);
}

// WBRE_WIP _ZN15rglCombo_button11set_value_iEi: GCC canonicalises the size clamp as last=items.size()-1 with a 64-bit compare, target uses a 32-bit modular-inverse count and cmovge; same bounds. [demoted seed=0x64d8fa638d8c802e: run #9 (float): call #0 differs: target=0x68000198(('__unk__', frozenset({0, 1, 2, 3}), (805306368, 4812096369043439616,]
inline void rglCombo_button::set_value_i(int v)
{
    value_i = v;
    if (f_300 - f_2fc <= 0)
    {
        value_i = -1;
        set_text(rglString(""));
    }
    else
    {
        int clamped;
        if (v < f_2fc)
            clamped = f_2fc;
        else if (v >= f_300)
            clamped = f_300 - 1;
        else
            clamped = v;
        int count = items.size();
        if (clamped >= count)
            clamped = count - 1;
        value_i = clamped;
        set_text(items[clamped]);
    }
}

#endif
