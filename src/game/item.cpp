// Item out-of-line (global) methods. See include/item.h for the class layout
// and the shared `item_kinds` / `Item_kind` declarations.

#include "../../include/item.h"
#include "../../src/rgl/rgl_resource_manager.h"

// The module.ini settings read here; only the named fields are pinned.
struct Module_ini_options
{
    char pad_0[0x290];
    int horse_speed_bonus_champion; // 0x290 modifier 34
    int horse_speed_bonus_heavy;    // 0x294 modifier 33
};
extern Module_ini_options module_ini_options;

int Item::accuracy() const
{
    if (item_id < 0)
        return 100;
    int v = item_kinds[item_id].accuracy_val;
    if (v == 0)
        v = 99;
    return v;
}

// WBRE_EQUIV _ZN4Item12set_modifierEi: inlined max_hitpoints should use a jump table only on the hp=100 path (if-chain otherwise); item_id > 0 is retested
void Item::set_modifier(int modifier)
{
    if ((unsigned)modifier > 42)
        return;
    cur_ammo = (modifier << 24) | (cur_ammo & 0xffffff);
    if (item_id >= 0 && !(item_kinds[item_id].properties & (1ULL << 34)))
        refill(0);
}

// WBRE_EQUIV _ZNK4Item12speed_ratingEv: the case blocks come out in reverse order and the default block is aligned (target: not aligned), 100 vs 92 bytes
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

// WBRE_EQUIV _ZNK4Item12horse_chargeEv: charge stays a byte (test dl / movzx eax, dl; target: int) and the case blocks are ordered differently; as int, GCC precomputes charge + n and uses cmov
// Horse charge adjusted by the modifier (the high byte of cur_ammo); 0
// without an item.
int Item::horse_charge() const
{
    if (item_id < 0)
        return 0;
    unsigned char charge = item_kinds[item_id].horse_charge;
    int result = 0;
    if (charge != 0)
    {
        switch ((unsigned)cur_ammo >> 24)
        {
        case 35:
            return charge + 1;
        case 36:
            return charge + 2;
        case 18:
            return charge + 4;
        }
        result = charge;
    }
    return result;
}

// Horse speed adjusted by the modifier (the high byte of cur_ammo), at least
// 1; 0 without an item or for a kind with no speed.
int Item::horse_speed() const
{
    if (item_id < 0)
        return 0;
    int speed = item_kinds[item_id].horse_speed;
    if (speed == 0)
        return 0;
    switch ((unsigned)cur_ammo >> 24)
    {
    case 30:
        speed -= 10;
        break;
    case 31:
        speed -= 4;
        break;
    case 33:
        speed += module_ini_options.horse_speed_bonus_heavy;
        break;
    case 34:
        speed += module_ini_options.horse_speed_bonus_champion;
        break;
    case 35:
        speed += 2;
        break;
    case 36:
        speed += 4;
        break;
    }
    if (speed < 1)
        speed = 1;
    return speed;
}

// Horse maneuver (the kind's speed rating) adjusted by the modifier, at least
// 1; 0 without an item or for a kind with no maneuver.
// WBRE_EQUIV _ZNK4Item14horse_maneuverEv: GCC if-converts the +2/-5 cases (cmove) where the target branches, 117 vs 109 bytes
int Item::horse_maneuver() const
{
    if (item_id < 0)
        return 0;
    int maneuver = item_kinds[item_id].speed_rating;
    if (maneuver == 0)
        return 0;
    switch ((unsigned)cur_ammo >> 24)
    {
    case 30:
        maneuver -= 5;
        break;
    case 31:
        maneuver -= 2;
        break;
    case 35:
        maneuver += 1;
        break;
    case 36:
        maneuver += 2;
        break;
    }
    if (maneuver < 1)
        maneuver = 1;
    return maneuver;
}

// WBRE_EQUIV _ZN9Item_kind26get_relevant_char_propertyERiS0_: GCC uses ja instead of jbe for the t-0xc<=3 check (branch inversion), 119 vs 135 bytes
void Item_kind::get_relevant_char_property(int &a, int &b)
{
    unsigned t = properties & 0xff;
    a = -1;
    b = -1;
    if (t - 2 <= 2 || t == 9)
    {
        a = 0;
        return;
    }
    if (t == 1)
    {
        b = 0x18;
        return;
    }
    if (t == 8)
    {
        b = 0x21;
        return;
    }
    if (t == 0xa)
    {
        b = 0x22;
        return;
    }
    if (t == 7)
    {
        b = 0x1a;
        return;
    }
    if (t - 0xc > 3)
        return;
    a = 0;
}

// WBRE_EQUIV _ZN9Item_kind26get_meta_mesh_for_modifierEi: register allocation and instruction ordering differ (161 vs 152 bytes); needed by matching Item::get_meta_mesh
void *Item_kind::get_meta_mesh_for_modifier(int modifier)
{
    if (modifier_count <= 0)
        return 0;
    unsigned long long mask = 1ULL << modifier;
    int best = -1;
    int i = 0;
    unsigned long long *p = (unsigned long long *)((char *)this + 0x348);
    do
    {
        unsigned long long flags = *p;
        if ((flags & 0xf000000000000000ULL) == 0)
        {
            if (best == -1)
                best = i;
            if (mask & flags)
                best = i;
        }
        i++;
        p = (unsigned long long *)((char *)p + 0xa0);
    } while (i != modifier_count);
    if (best < 0)
        return 0;
    void *mesh = meta_mesh_ptrs[best];
    if (mesh)
        return mesh;
    mesh = rgl_rm.create_meta_mesh_copy(meta_mesh_entries[best].mesh_name, true);
    meta_mesh_ptrs[best] = mesh;
    return mesh;
}

// WBRE_EQUIV _ZNK9Item_kind16is_auto_refilledEv: only branch polarity/scheduling differs (branchless setbe/sete/or vs branches), logic identical
bool Item_kind::is_auto_refilled() const
{
    unsigned t = properties & 0xff;
    if (t - 5 <= 2 || t == 0xa)
        return (properties >> 34 & 1) ^ 1;
    return 0;
}

// WBRE_EQUIV _ZN9Item_kind26has_meta_mesh_for_modifierEi: identical guard/loop/cmovs; target places the cold `return 0` block right after the epilogue (unaligned) while GCC 5.4 aligns it to +0x60 (8-byte nop pad, 99 vs 91 bytes), and the loop-exit cmp operand order differs
bool Item_kind::has_meta_mesh_for_modifier(int modifier)
{
    unsigned long long mask = 1ULL << modifier;
    int count = modifier_count;
    if (count <= 0)
        return 0;
    int best = -1;
    int i = 0;
    unsigned long long *p = (unsigned long long *)((char *)this + 0x348);
    do
    {
        unsigned long long flags = *p;
        if ((flags & 0xf000000000000000ULL) == 0)
        {
            if (best == -1)
                best = i;
            if (mask & flags)
                best = i;
        }
        i++;
        p = (unsigned long long *)((char *)p + 0xa0);
    } while (count != i);
    return (~best) >> 31;
}

// WBRE_EQUIV _ZNK9Item_kind24get_default_ammo_item_idEv: identical type->ammo mapping (incl. branchless sbb/and/sub) and scan loop; GCC 5.4 tail-merges the two `return -1` exits (118B) while the target splits them with `mov eax,-1` hoisted before the guard (126B)
int Item_kind::get_default_ammo_item_id() const
{
    unsigned t = properties & 0xff;
    int ammo;
    if (t == 9)
        ammo = 6;
    else if (t == 8)
        ammo = 5;
    else if ((unsigned)(t - 16) < 2)
        ammo = 0x12;
    else
        ammo = -1;
    int result = -1;
    if (num_item_kinds < 1)
        return result;
    for (int i = 0; i < num_item_kinds; i++)
    {
        unsigned long long p = item_kinds[i].properties;
        if ((unsigned char)p == ammo && (p & 0x8000ULL))
            return i;
    }
    return result;
}
