// Out-of-line inline definition of rglCombo_button::set_value_i.

#ifndef WBRE_RGL_COMBO_BUTTON_SET_VALUE_H
#define WBRE_RGL_COMBO_BUTTON_SET_VALUE_H

#include "rgl_combo_button.h"
#include "rgl_string.h"

// WBRE_EQUIV _ZN15rglCombo_button11set_value_iEi: GCC canonicalises the size clamp as last=items.size()-1 with a 64-bit compare, target uses a 32-bit modular-inverse count and cmovge; same bounds.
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
