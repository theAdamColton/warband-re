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

// WBRE_EQUIV _ZN4Item16assign_item_kindEi: guard chain is byte-identical; only the tail differs — the target if-converts the hit-point tail (xor/cmp/cmovg on a shared store, 155B) while GCC 5.4 emits three direct constant stores (133B); semantics identical
// Sets the item kind, clearing the quantity/modifier byte, and gives one-hitter
// quivers (types 1, 7 and 19 that are not auto-refilled) their default load.
void Item::assign_item_kind(int kind)
{
    item_id = kind;
    cur_ammo = 0;
    if (kind < 0)
        return;
    const Item_kind &k = item_kinds[kind];
    if (k.properties >> 34 & 1)
        return;
    if (kind <= 0)
        return;
    unsigned t = (unsigned char)k.properties;
    if (((t - 5) & ~4u) <= 1u)
        return;
    if ((unsigned)(t - 0x10) <= 2)
        return;
    if (t > 0x13)
        return;
    if (!(0x80082ULL >> t & 1))
        return;
    int hp = k.hit_points;
    if (hp == 0)
    {
        if (t == 1)
            cur_ammo = 100;
        else
            cur_ammo = 0;
    }
    else if (hp > 0)
        cur_ammo = hp;
    else
        cur_ammo = 1;
}

// WBRE_EQUIV _ZNK4Item13strike_damageEi: identical guard/switch/jump-table logic; the target keeps the damage byte in eax and tests it as a dword (test eax,eax / jne into the switch, 156B) while GCC 5.4 keeps it in al/edx, inverts the branch (test al,al / je) and if-converts the case blocks to lea (148B)
// Base strike damage (the low byte of the kind's swing/thrust damage) adjusted
// by the modifier (the high byte of cur_ammo); 0 without an item or a kind
// without that damage.
int Item::strike_damage(int hand) const
{
    if (item_id < 0)
        return 0;
    const Item_kind &k = item_kinds[item_id];
    unsigned char damage = hand == 0 ? (unsigned char)k.thrust_damage : (unsigned char)k.swing_damage;
    if (damage != 0)
    {
        switch (kind)
        {
        case 1:
            return damage - 5;
        case 2:
        case 3:
            return damage - 3;
        case 4:
            return damage - 1;
        case 7:
            return damage - 2;
        case 0xa:
            return damage + 1;
        case 0xd:
        case 0x13:
            return damage + 3;
        case 0xe:
            return damage + 4;
        case 0x11:
            return damage + 5;
        case 0x12:
            return damage + 2;
        }
    }
    return damage;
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

// WBRE_EQUIV _ZN9Item_kind24get_meshes_for_modifier_Ei: identical selection loop, warning/push-back path, meta-mesh creation and vector copy (same reload-after-alloc memmove shape); only codegen differs (target keeps best/count/entry-ptr in rbx/r8/rdx and lays the cold blocks out differently, 486 vs 485 bytes)
// Collects every LOD mesh of the item's meta mesh for `modifier`: the first
// default (untagged) entry is the fallback, any entry whose modifier bit is
// set wins; the meta mesh is created on first use. An invalid variation warns
// and falls back to the entry before the table (never taken in practice).
std::vector<rglMesh *> Item_kind::get_meshes_for_modifier_(int modifier)
{
    unsigned long long mask = 1ULL << modifier;
    int count = modifier_count;
    int best = -1;
    if (count > 0)
    {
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
    }
    rglMeta_mesh *mesh;
    if (best < 0)
    {
        rgl_warning("(invalid item variation) give error here?");
        mesh = (rglMeta_mesh *)meta_mesh_ptrs[-1];
        mesh->lods[0].meshes.push_back((rglMesh *)0);
    }
    else
    {
        mesh = (rglMeta_mesh *)meta_mesh_ptrs[best];
        if (!mesh)
        {
            mesh = rgl_rm.create_meta_mesh_copy(meta_mesh_entries[best].mesh_name, true);
            meta_mesh_ptrs[best] = mesh;
        }
    }
    std::vector<rglMesh *> src = mesh->lods[0].meshes;
    return src;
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
