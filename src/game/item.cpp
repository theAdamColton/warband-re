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

// WBRE_WIP _ZN4Item12set_modifierEi: inlined max_hitpoints should use a jump table only on the hp=100 path (if-chain otherwise); item_id > 0 is retested
void Item::set_modifier(int modifier)
{
    if ((unsigned)modifier > 42)
        return;
    cur_ammo = (modifier << 24) | (cur_ammo & 0xffffff);
    if (item_id >= 0 && !(item_kinds[item_id].properties & (1ULL << 34)))
        refill(0);
}

// WBRE_WIP _ZNK4Item12speed_ratingEv: the case blocks come out in reverse order and the default block is aligned (target: not aligned), 100 vs 92 bytes
// Weapon speed adjusted by the modifier (the high byte of cur_ammo): 3 and 19
// cost 3, 18 costs 2, 17 adds 1 and 13 adds 3. 100 without an item.
int Item::speed_rating() const
{
    if (item_id < 0)
        return 100;
    int speed = item_kinds[item_id].speed_rating;
    if (speed == 0)
        return 0;
    switch ((unsigned)cur_ammo >> 24)
    {
    case 3:
    case 19:
        return speed - 3;
    case 13:
        return speed + 3;
    case 18:
        return speed - 2;
    case 17:
        return speed + 1;
    }
    return speed;
}
