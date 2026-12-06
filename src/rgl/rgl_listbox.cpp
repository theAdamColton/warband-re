#include "rgl_listbox.h"

// WBRE_EQUIV _ZN10rglListbox11set_value_iEi: same logic (clamp v into [f_2fc, f_300-1] and then into the
// item range, -1 when the window is empty, then set_value_i(1/0) on every child by selection); the target
// keeps the definition out of the header TU (so add_item/insert_item emit virtual calls to it), our GCC
// reloads m_children begin/size per iteration and picks different callee-saved registers.
__attribute__((weak)) void rglListbox::set_value_i(int v)
{
    int hi = f_300;
    int lo = f_2fc;
    value_i = v;
    if (hi - lo <= 0)
    {
        value_i = -1;
    }
    else if (v < lo)
    {
        int n = (int)items.size();
        int v2 = lo;
        if (v2 >= n)
            v2 = n - 1;
        value_i = v2;
    }
    else if (v >= hi)
    {
        if (lo > hi - 1)
            value_i = lo; // wrapped window: the target stores f_2fc raw, skipping the item clamp
        else
        {
            int n = (int)items.size();
            int v2 = hi - 1;
            if (v2 >= n)
                v2 = n - 1;
            value_i = v2;
        }
    }
    else
    {
        int n = (int)items.size();
        int v2 = v;
        if (v2 >= n)
            v2 = n - 1;
        value_i = v2;
    }
    int count = (int)m_children.size();
    for (int i = 0; i < count; i++)
        m_children[i]->set_value_i(value_i == i ? 1 : 0);
}