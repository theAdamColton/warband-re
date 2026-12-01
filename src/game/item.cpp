// Item out-of-line (global) method. See include/item.h for the class layout
// and the shared `item_kinds` / `Item_kind` declarations. The remaining Item
// methods (kind-dispatching getters, jump-table accessors, and the inline
// weak forms) are left undefined: they either rely on per-`kind` dispatch
// that is not byte-stable, or were emitted by an older compiler.

#include "../../include/item.h"

int Item::accuracy() const
{
    if (item_id < 0)
        return 100;
    int v = item_kinds[item_id].accuracy_val;
    if (v == 0)
        v = 99;
    return v;
}
