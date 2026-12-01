// Item out-of-line (global) method. See include/item.h for the class layout
// and the shared `item_kinds` / `Item_kind` declarations. The remaining Item
// methods (kind-dispatching getters, jump-table accessors, and the inline
// weak forms) are left undefined: they either rely on per-`kind` dispatch
// that is not byte-stable, or were emitted by an older compiler.

#include "../../include/item.h"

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

// WBRE_WIP _ZNK4Item12horse_chargeEv: charge stays a byte (test dl / movzx eax, dl; target: int) and the case blocks are ordered differently; as int, GCC precomputes charge + n and uses cmov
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
// WBRE_WIP _ZNK4Item14horse_maneuverEv: GCC if-converts the +2/-5 cases (cmove) where the target branches, 117 vs 109 bytes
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
