// Item::head_armor / Item::body_armor: inline (weak) in the original but
// never inlined into its callers, which only see the declarations in item.h
// and call the out-of-line copy.

#ifndef WBRE_ITEM_ARMOR_H
#define WBRE_ITEM_ARMOR_H

#include "item.h"

// WBRE_EQUIV _ZNK4Item10head_armorEv: GCC if-converts the v<0 branch (cmovns) and uses memory compare for bounds check; target uses register compare and branch
inline int Item::head_armor() const
{
    if (item_id < 0)
        return 0;
    int v = item_kinds[item_id].head_armor_val;
    if (v != 0)
    {
        int k = kind;
        switch (k)
        {
        case 1:
            v -= 4;
            break;
        case 2:
        case 0x15:
            v -= 3;
            break;
        case 5:
        case 0x16:
            v -= 2;
            break;
        case 7:
            v -= 1;
            break;
        case 0x12:
        case 0x1a:
            v += 3;
            break;
        case 0x18:
            v += 1;
            break;
        case 0x19:
            v += 2;
            break;
        case 0x1b:
            v += 4;
            break;
        case 0x1d:
            v += 6;
            break;
        }
        if (v < 0)
            return 0;
    }
    return v;
}

// WBRE_EQUIV _ZNK4Item10body_armorEv: GCC if-converts the v<0 branch (cmovns) and uses memory compare for bounds check; target uses register compare and branch
inline int Item::body_armor() const
{
    if (item_id < 0)
        return 0;
    int v = item_kinds[item_id].body_armor_val;
    if (v != 0)
    {
        int k = kind;
        switch (k)
        {
        case 1:
            v -= 4;
            break;
        case 2:
        case 0x15:
            v -= 3;
            break;
        case 5:
        case 0x16:
            v -= 2;
            break;
        case 7:
            v -= 1;
            break;
        case 0x12:
        case 0x1a:
            v += 3;
            break;
        case 0x18:
            v += 1;
            break;
        case 0x19:
            v += 2;
            break;
        case 0x1b:
            v += 4;
            break;
        case 0x1d:
            v += 6;
            break;
        }
        if (v < 0)
            return 0;
    }
    return v;
}

#endif
