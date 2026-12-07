// Reconstructed Item: a lightweight game object (no vtable). `item_id` (0x0)
// and `cur_ammo` (0x4) are the members this object carries; every other item
// datum is looked up through the global `item_kinds` table (a pointer to
// 0xd28-byte `Item_kind` entries) indexed by `item_id`. `kind` is the high
// byte of `cur_ammo` (offset 0x7), hence the union.
//
// `item_kinds` is a pointer (not an array): the reconstructed methods address
// it as `item_kinds[item_id].field`, which the compiler lowers to a 64-bit
// `item_id * 0xd28` scale plus a load-add of the pointer. (agent.cpp sees the
// same symbol as a char array for its byte-offset reads; the two declarations
// live in separate translation units.)

#ifndef WBRE_ITEM_H
#define WBRE_ITEM_H

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../src/rgl/rgl_entity.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_string.h"
#include "language_manager.h"

struct rglMatrix_frame;

// One entry of the global item-data table; 0xd28 bytes. Named fields sit at
// their absolute offsets; the rest is opaque padding.
// Small owned pointer range used by Item_kind; the destructor frees `begin`.
struct Item_kind_mesh_list
{
    void *begin;    // 0x210
    void *end;      // 0x218
    void *capacity; // 0x220

    Item_kind_mesh_list() : begin(0), end(0), capacity(0) {}
    ~Item_kind_mesh_list()
    {
        if (begin)
            ::operator delete(begin);
    }
};

struct Item_kind
{
    rglString key;               // 0x000
    rglString untranslated_name; // 0x098
    rglString name;              // 0x130 (0x98 bytes, ends 0x1c8)
    int factions[16];            // 0x1c8 factions allowed to use the item
    int num_factions;            // 0x208
    char pad_20c[0x210 - 0x20c];
    Item_kind_mesh_list field_210; // 0x210 (0x18 bytes)
    float field_228;               // 0x228
    int modifier_count;            // 0x22c
    void *meta_mesh_ptrs[16];      // 0x230 (16 * 8 = 0x80, ends 0x2b0)

    Item_kind();
    ~Item_kind();

    // 16 inline entries, each 0xa0 bytes: rglString(0x98) + u64 flags(8)
    struct
    {
        rglString mesh_name;      // offset 0x00 within entry
        unsigned long long flags; // offset 0x98
    } meta_mesh_entries[16];      // 0x2b0..0xcb0

    unsigned long long properties;   // 0xcb0 low byte: item type
    unsigned long long capabilities; // 0xcb8 bits 36..39: ranged reload kind
    int value;                       // 0xcc0 item value
    char pad_cc4[4];
    unsigned long long field_cc8; // 0xcc8
    char pad_cd0[0xcd0 - 0xcd0];
    int hit_points;     // 0xcd0
    int difficulty;     // 0xcd4
    int speed_rating;   // 0xcd8
    int horse_speed;    // 0xcdc
    int head_armor_val; // 0xce0
    int body_armor_val; // 0xce4
    int accuracy_val;   // 0xce8
    float weight;       // 0xcec
    int missile_len;    // 0xcf0 (Missile::missile_length casts this int to float)
    int max_ammo;       // 0xcf4
    union
    {
        unsigned char horse_charge; // 0xcf8 (horses)
        int swing_damage;           // 0xcf8 low byte: damage, bits 8-9: damage type
    };
    int thrust_damage; // 0xcfc low byte: damage, bits 8-9: damage type (0 cut, 1 pierce, 2 blunt)
    float field_d00;   // 0xd00
    int field_d04;     // 0xd04
    float field_d08;   // 0xd08
    char pad_d0c[4];
    int field_d10; // 0xd10
    char pad_d14[4];
    void *field_d18; // 0xd18
    int field_d20;   // 0xd20
    char pad_d24[0xd28 - 0xd24];

    void get_relevant_char_property(int &a, int &b);
    void *get_meta_mesh_for_modifier(int kind);
    bool is_auto_refilled() const;
    void get_holster_frame(rglMatrix_frame &frame, int &bone, int &flags) const;
    const rglString *get_plural_name() const;
    bool has_meta_mesh_for_modifier(int modifier);
    std::vector<rglMesh *> get_meshes_for_modifier_(int modifier);
    int get_default_ammo_item_id() const;
    int get_bone_no_to_attach() const;
    rglMatrix_frame get_weapon_frame() const;
};

inline Item_kind::Item_kind()
{
    field_d10 = 0;
    field_d18 = 0;
    field_d20 = 0;
    field_228 = 1.0f;
    properties = 0;
    field_210.end = field_210.begin;
    value = 10;
    field_cc8 = 0;
    modifier_count = 0;
    field_d00 = 1.0f;
    field_d08 = 1.0f;
    field_d04 = 100;
    num_factions = 0;
    __builtin_memset(meta_mesh_ptrs, 0, sizeof(meta_mesh_ptrs));
}

// Releases one cached meta mesh: clears every LOD (deleting only the meshes
// this meta mesh owns), destroys the name and the LOD vectors, then deletes
// the meta mesh itself.
static inline void item_kind_release_meta_mesh(rglMeta_mesh *mesh)
{
    for (int l = 0; l < mesh->num_lods; l++)
    {
        std::vector<rglMesh *> &meshes = mesh->lods[l].meshes;
        size_t j = 0;
        while (j < meshes.size())
        {
            if (meshes[j] && !meshes[j]->is_shared)
                delete meshes[j];
            meshes[j] = 0;
            j++;
        }
        meshes.clear();
    }
    mesh->name.~rglString();
    rglMesh_lod *lod = mesh->lods + 5;
    while (lod != mesh->lods)
    {
        lod--;
        std::vector<rglMesh *> &meshes = lod->meshes;
        for (size_t j = 0; j < meshes.size(); j++)
        {
            if (meshes[j])
            {
                delete meshes[j];
                meshes[j] = 0;
            }
        }
        if (meshes.data())
            ::operator delete(meshes.data());
    }
    ::operator delete(mesh);
}

// WBRE_EQUIV _ZN9Item_kindD2Ev: see D1
// WBRE_EQUIV _ZN9Item_kindD1Ev: identical release loops (cached meta meshes,
// field_d18 entry array, meta_mesh_entries, members); only GCC register
// allocation (r12-r15 assignments) and loop padding/operand order differ
// (558 vs 576 bytes)
inline Item_kind::~Item_kind()
{
    for (int i = 0; i < 16; i++)
    {
        if (meta_mesh_ptrs[i])
        {
            item_kind_release_meta_mesh((rglMeta_mesh *)meta_mesh_ptrs[i]);
            meta_mesh_ptrs[i] = 0;
        }
    }
    if (field_d18)
    {
        char *base = (char *)field_d18;
        char *end = base + ((long *)base)[-1] * 0xc0;
        if (end != base)
        {
            char *p = end;
            do
            {
                p -= 0xc0;
                char *owned = *(char **)(p + 8);
                if (owned)
                    ::operator delete[](owned);
                ((rglString *)(p + 0x18))->~rglString();
            } while (field_d18 != p);
        }
        ::operator delete[](base - 8);
    }
    // meta_mesh_entries, field_210, name, untranslated_name and key are
    // destroyed implicitly (reverse declaration order).
}

// One entry of the global item-modifier table; 0x138 bytes. `name` holds the
// translated format string (usually "<modifier> %s"); `untranslated_name` is
// the fallback.
struct Item_modifier
{
    rglString untranslated_name; // 0x000
    rglString name;              // 0x098
    float price;                 // 0x130 value multiplier
    char pad_134[0x138 - 0x134];
};

extern Item_kind *item_kinds;
extern int num_item_kinds;
extern Item_modifier item_modifiers[];

class Item
{
  public:
    int type() const
    {
        return item_kinds[item_id].properties & 0xff;
    }

    // global (out-of-line) methods
    rglMeta_mesh *create_item_meta_mesh(float scale, int troop) const;
    int accuracy() const;
    void assign_item_kind(int kind);
    void set_modifier(int modifier);
    int strike_damage(int hand) const;
    int speed_rating() const;
    int horse_charge() const;
    int horse_speed() const;
    int horse_maneuver() const;

    // weak (inline) methods
    void *get_meta_mesh() const;
    int max_ammo() const;
    int max_hitpoints() const;
    int head_armor() const;
    int body_armor() const;
    int leg_armor() const;
    int get_difficulty() const;
    rglString get_mesh_name__() const;
    rglMeta_mesh *get_extra_meta_mesh(unsigned long long const &tag) const;
    void refill(int new_value);
    void increase_spent_ammo(int n);
    void get_name(char *out) const;

    int item_id; // 0x0
    union
    {
        int cur_ammo; // 0x4
        int amount;   // 0x4 (equipment slot quantity view)
        struct
        {
            unsigned char b0;
            unsigned char b1;
            unsigned char b2;
            unsigned char kind; // 0x7 high byte of cur_ammo
        };
    };
};

// Fills `out` (0x80 bytes) with the translated item name, optionally prefixed
// with the translated modifier name. An invalid item yields an error marker.
inline void Item::get_name(char *out) const
{
    if (item_id < 0)
    {
        strcpy(out, "ERROR: INVALID ITEM");
        return;
    }
    int modifier = kind;
    const Item_kind &item = item_kinds[item_id];
    const rglString *name = language_manager.get_data_text(item.name);
    rglString text(name != 0 ? *name : item.untranslated_name);
    text.replace_underscores_with_spaces();
    if (modifier != 0)
    {
        char *base = text.char_p();
        const Item_modifier &mod = item_modifiers[modifier];
        const rglString *modifier_name = language_manager.get_data_text(mod.name);
        if (modifier_name == 0)
            modifier_name = &mod.untranslated_name;
        snprintf(out, 0x80, modifier_name->char_p(), base);
    }
    else
        snprintf(out, 0x80, "%s", text.char_p());
}

// WBRE_EQUIV _ZNK4Item19get_extra_meta_meshERKy: identical guard/loop/tag-match logic; only the ordering of the loop-invariant setup (xor eax / mov r10d,-1) and the loop-exit cmp operand order differ (239 vs 233 bytes)
// The cached extra meta mesh whose entry tag (`tag`) matches the entry's high
// bits, preferring one that also carries the current modifier; created on first
// use. Null when the item is invalid or no entry matches.
inline rglMeta_mesh *Item::get_extra_meta_mesh(unsigned long long const &tag) const
{
    if (item_id < 0 || item_id >= num_item_kinds)
        return 0;
    Item_kind &k = item_kinds[item_id];
    unsigned long long mask = 1ULL << kind;
    if (k.modifier_count <= 0)
        return 0;
    int best = -1;
    int i = 0;
    do
    {
        unsigned long long flags = k.meta_mesh_entries[i].flags;
        unsigned long long hi = flags & 0xf000000000000000ULL;
        if (hi != 0 && hi == tag)
        {
            if (best == -1)
                best = i;
            if (mask & flags)
                best = i;
        }
        i++;
    } while (i != k.modifier_count);
    if (best < 0)
        return 0;
    void *mesh = k.meta_mesh_ptrs[best];
    if (mesh)
        return (rglMeta_mesh *)mesh;
    mesh = rgl_rm.create_meta_mesh_copy(k.meta_mesh_entries[best].mesh_name, true);
    k.meta_mesh_ptrs[best] = mesh;
    return (rglMeta_mesh *)mesh;
}

// WBRE_WIP _ZNK4Item15get_mesh_name__Ev: body is the target's instruction-for-instruction (guard, tag/modifier cmov scan, both rglString returns) except the loop-exit cmp operand order and the placement/padding of the two cold blocks (218 vs 220 bytes); EQUIV cannot verify it because the harness seeds only rdi (the hidden sret pointer) for a no-parameter member return, so both sides stay at 1/13 blocks
// The mesh name of the item's first meta mesh entry that carries no tag (or,
// failing that, one carrying the current modifier); the kind's own name when
// it has no usable entry.
inline rglString Item::get_mesh_name__() const
{
    if (item_id < 0 || item_id >= num_item_kinds)
        return rglString("Error: Invalid item");
    const Item_kind &k = item_kinds[item_id];
    unsigned long long mask = 1ULL << kind;
    int count = k.modifier_count;
    if (count > 0)
    {
        int best = -1;
        int i = 0;
        do
        {
            unsigned long long flags = k.meta_mesh_entries[i].flags;
            if ((flags & 0xf000000000000000ULL) == 0)
            {
                if (best == -1)
                    best = i;
                if (mask & flags)
                    best = i;
            }
            i++;
        } while (i != count);
        if (best < 0)
            return k.name;
        return k.meta_mesh_entries[best].mesh_name;
    }
    return k.name;
}

// Tail-calls Item_kind::get_meta_mesh_for_modifier with the modifier (kind).
inline void *Item::get_meta_mesh() const
{
    if (item_id < 0)
        return 0;
    if (item_id >= num_item_kinds)
        return 0;
    return item_kinds[item_id].get_meta_mesh_for_modifier(kind);
}

// get_plural_name: returns the translated plural name; falls back to `this` if no translation found.
inline const rglString *Item_kind::get_plural_name() const
{
    const rglString *text = language_manager.get_data_text(name + rglString("_pl"));
    return text != 0 ? text : (const rglString *)this;
}

// Item difficulty adjusted by the modifier; 0 without an item or difficulty.
inline int Item::get_difficulty() const
{
    if (item_id < 0)
        return 0;
    int difficulty = item_kinds[item_id].difficulty;
    if (difficulty != 0)
    {
        int k = (unsigned)cur_ammo >> 24;
        if ((item_kinds[item_id].properties & 0xff) == 1)
        {
            if (k == 0x21)
                return difficulty - 1;
            if (k == 0x20)
                return difficulty + 1;
            if (k == 0x24)
                difficulty += 2;
        }
        else
        {
            if (k == 0x12)
                return difficulty + 1;
            if (k == 0x13)
                return difficulty + 2;
            if (k == 0x11)
                difficulty += 4;
        }
    }
    return difficulty;
}

// WBRE_EQUIV _ZNK4Item8max_ammoEv: n is spilled across floorf and the epilogue is shrink-wrapped (target keeps n in rbx), 147 vs 140 bytes
// Ammo capacity; the large bag modifier (42) adds 13%, rounded, at least 1.
inline int Item::max_ammo() const
{
    if (item_id < 0)
        return 0;
    int n = item_kinds[item_id].max_ammo;
    if (n != 0 && kind == 42)
    {
        float x = n * 0.13f;
        float f = floorf(x);
        int i = (int)f;
        int bonus;
        if (x - f <= 0.5f)
            bonus = i;
        else
            bonus = i + 1;
        if (bonus < 1)
            bonus = 1;
        n += bonus;
    }
    return n;
}

// WBRE_EQUIV _ZN4Item19increase_spent_ammoEi: identical logic (inlined max_ammo, floorf spill slots, cmov cap); the target tests the modifier with (cur_ammo >> 24) == 42 and keeps n in r12 while GCC 5.4 reads the byte at offset 7, uses eax, and tail-merges the cold blocks (200 vs 189 bytes)
// Adds `n` spent rounds to the item, capped at the (modifier-adjusted) ammo
// capacity; the modifier byte is preserved.
inline void Item::increase_spent_ammo(int n)
{
    int spent = (cur_ammo & 0xff) + n;
    int max = max_ammo();
    if (spent > max)
        spent = max;
    cur_ammo = (cur_ammo & 0xffffff00) | spent;
}

// WBRE_EQUIV _ZNK4Item13max_hitpointsEv: the modifier switch is lowered differently from the original
inline int Item::max_hitpoints() const
{
    if (item_id < 0)
        return 1;
    const Item_kind &k = item_kinds[item_id];
    int hp = k.hit_points;
    if ((k.properties & 0xff) == 1 && hp == 0)
        hp = 100;
    else if (hp == 0)
        return 0;
    switch ((unsigned)cur_ammo >> 24)
    {
    case 1:
        hp -= 56;
        break;
    case 5:
        hp -= 26;
        break;
    case 0x12:
        hp += 10;
        break;
    case 0x19:
        hp += 47;
        break;
    case 0x1b:
        hp += 83;
        break;
    case 0x1d:
        hp += 155;
        break;
    case 0x20:
        hp += 5;
        break;
    }
    if (hp < 1)
        hp = 1;
    return hp;
}

// WBRE_EQUIV _ZN4Item6refillEi: the original keeps max_hitpoints out of line and reads the type as a byte
inline void Item::refill(int spent)
{
    if (item_id > 0)
    {
        int t = item_kinds[item_id].properties & 0xff;
        if (t == 16 || t == 17 || t == 18 || t == 5 || t == 6 || t == 9 || t == 10)
        {
            if (spent == 0)
                cur_ammo &= 0xffffff00;
            else
            {
                int max = max_ammo();
                int n = (cur_ammo & 0xff) - spent;
                if (n < 0)
                    n = 0;
                else if (n >= max)
                    n = max;
                cur_ammo = (cur_ammo & 0xffffff00) | n;
            }
        }
        else if (t == 1 || t == 7 || t == 19)
            cur_ammo = (cur_ammo & 0xffff0000) | max_hitpoints();
    }
}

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

// WBRE_EQUIV _ZNK4Item9leg_armorEv: GCC if-converts the v<0 branch (cmovns) and uses memory compare for bounds check; target uses register compare and branch
inline int Item::leg_armor() const
{
    if (item_id < 0)
        return 0;
    int v = item_kinds[item_id].accuracy_val;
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

// Maps the item kind to the bone used to attach it (missiles/hands/etc.).
// WBRE_EQUIV _ZNK9Item_kind21get_bone_no_to_attachEv: identical mapping (bits 8-11 select 0xe/0x13/0xc/-1; bitmask 0x3061c -> 0x13, c==8 -> 0xe, c==7 -> 0xc); only codegen differs: GCC if-converts the c>0x11 branch (pre-set eax=-1) and keeps r in edx with or-0x13 vs the target's xor/sbb/and-0x14/sub-1 chain in eax with a separate c>0x11 block (119 vs 129 bytes)
inline int Item_kind::get_bone_no_to_attach() const
{
    unsigned p = (unsigned)properties;
    if (p & 0xf00)
    {
        unsigned q = p & 0xf00;
        if (q == 0x100)
            return 0xe;
        if (q == 0x200)
            return 0x13;
        return q == 0x300 ? 0xc : -1;
    }
    int c = p & 0xff;
    int r;
    if (c > 0x11)
        r = -1;
    else
    {
        r = ((0x3061cULL >> c) & 1) ? 0x13 : -1;
        if (c == 8)
            return 0xe;
    }
    if (c == 7)
        r = 0xc;
    return r;
}

// The melee weapon's attachment frame. Default is the identity basis; item
// kinds flagged 0x40000 in the low capability bits get a mirrored basis,
// and kinds with the high properties bit get a fixed rotated basis (or a
// sheathed-style basis plus origin offset for the 0xa0000000 tag).
__attribute__((stack_protect, noinline)) inline rglMatrix_frame Item_kind::get_weapon_frame() const
{
    rglMatrix_frame frame;
    frame.rot_s.x = 1.0f;
    frame.rot_s.y = 0.0f;
    frame.rot_s.z = 0.0f;
    frame.rot_f.x = 0.0f;
    frame.rot_f.y = 1.0f;
    frame.rot_f.z = 0.0f;
    frame.rot_u.x = 0.0f;
    frame.rot_u.y = 0.0f;
    frame.rot_u.z = 1.0f;
    frame.o.x = 0.0f;
    frame.o.y = 0.0f;
    frame.o.z = 0.0f;
    if ((capabilities & 0xff000ULL) == 0x40000ULL)
    {
        frame.rot_f.x = -0.0f;
        frame.rot_f.y = -1.0f;
        frame.rot_f.z = -0.0f;
        frame.rot_s.x = -1.0f;
        frame.rot_s.y = -0.0f;
        frame.rot_s.z = -0.0f;
    }
    else if (properties & 0x4000000000000ULL)
    {
        if ((capabilities & 0x7f0000000ULL) == 0xa0000000ULL)
        {
            frame.rot_f.x = -0.0f;
            frame.rot_f.y = -1.0f;
            frame.rot_f.z = -0.0f;
            frame.rot_u.x = -0.0f;
            frame.rot_u.y = -0.0f;
            frame.rot_u.z = -1.0f;
            float angle = 0.725f;
            frame.rotate_about_up(angle);
            frame.o.x = 0.0f;
            frame.o.z = 0.0f;
            frame.o.y = missile_len * 0.01f;
        }
        else
        {
            // The original stores the four axes as packed 8-byte constants
            // (rot_s = {-0.999334, -0.0364919, -0, 0}, rot_f = {0.0364919,
            // -0.999334, 0, 0}); the disassembly shows DImode stores.
            unsigned long long *axes = (unsigned long long *)&frame;
            axes[0] = 0xbd157887bf7fd45aULL;
            axes[1] = 0x80000000ULL;
            axes[3] = 0;
            axes[2] = 0xbf7fd45a3d157887ULL;
            frame.o.y = missile_len * 0.01f - 0.2f;
        }
    }
    return frame;
}

// Index of the item kind named `name`, or 0 when no kind matches. A valid
// `hint` index is checked first.
inline int get_item_kind_by_name(const rglString &name, const int &hint)
{
    if (hint >= 0 && hint < num_item_kinds && item_kinds[hint].name.same_as(name))
        return hint;
    for (int i = 0; num_item_kinds > i; i++)
    {
        if (item_kinds[i].name.same_as(name))
            return i;
    }
    return 0;
}

#endif
