// Troop: a troop definition with name, id, and associated text entries.
// The rglString at offset 0x08 is destroyed via tail call in the destructor.

#ifndef WBRE_TROOP_H
#define WBRE_TROOP_H

#include "../src/rgl/rgl_string.h"
#include "game.h"
#include "item.h"

static int troop_min(int a, int b)
{
    return a < b ? a : b;
}

class Troop
{
  public:
    ~Troop()
    {
        if (f_1058)
            ::operator delete(f_1058);
    }

    const rglString *get_plural_name() const;
    void set_age(float age);

    // WBRE_EQUIV _ZNK5Troop32can_put_item_into_equipment_slotERK4ItemRKi: target calls Item::get_difficulty out of line, but in the standalone header TU GCC 5.4 inlines it; properties is also kept as a qword rather than reloaded as a byte
    bool can_put_item_into_equipment_slot(const Item &item, const int &slot) const
    {
        const Item_kind &kind = item_kinds[item.item_id];
        unsigned char type = kind.properties;
        if (flags & 0x10)
        {
            int attr;
            int skill;
            item_kinds[item.item_id].get_relevant_char_property(attr, skill);
            int level;
            if (attr >= 0)
                level = (&strength)[attr];
            else if (skill >= 0)
            {
                level = get_skill_level(skill);
                if (skills[skill].max_level < level)
                    level = skills[skill].max_level;
            }
            else
                level = 0;
            if (level < item.get_difficulty())
                return false;
        }
        if ((unsigned)slot < 4)
        {
            if ((unsigned char)(type - 5) <= 2 || type == 0x12)
                return true;
            if (type <= 0x11 && ((0x3071cULL >> type) & 1))
                return true;
            return false;
        }
        switch (slot)
        {
        case 4:
            return type == 0xc;
        case 5:
            return type == 0xd;
        case 6:
            return type == 0xe;
        case 7:
            return type == 0xf;
        case 8:
            return type == 1;
        case 9:
            return type == 1 || (type == 0xb && ((kind.properties >> 19) & 1));
        }
        return false;
    }

    // WBRE_EQUIV _ZNK5Troop9can_equipERK4Item: only register allocation differs (this/item in rbp/rbx and level/required in edx/ecx are swapped); identical code otherwise
    bool can_equip(const Item &item) const
    {
        int attr;
        int skill;
        item_kinds[item.item_id].get_relevant_char_property(attr, skill);
        int level;
        if (attr >= 0)
            level = (&strength)[attr];
        else if (skill >= 0)
        {
            level = get_skill_level(skill);
            if (skills[skill].max_level < level)
                level = skills[skill].max_level;
        }
        else
            level = 0;
        return level >= item.get_difficulty();
    }

    int get_skill_level(int skill) const
    {
        return (skill_levels[skill / 8] >> (skill % 8 * 4)) & 0xf;
    }

    // Pick the best item for equipment slot `slot` out of the inventory. Defined
    // elsewhere in the binary; only declared here.
    bool equip_slot(int seed, int slot, unsigned long long must, unsigned long long mustnot, int type,
                    int type2, int type3, bool cheapest);

    // Fill the ten equipment slots: everything currently equipped goes back into
    // the inventory, then each slot is filled with the best matching item.
    // WBRE_EQUIV _ZN5Troop11equip_slotsEiibb: same sequence of equip_slot calls,
    // guards and flag updates; only the loop rotation, register allocation and
    // the unequip/add loop shape differ (the target indexes inv by element, GCC
    // walks a pointer and peels its first iteration)
    void equip_slots(int seed, int unused, bool civilian, bool no_helmet)
    {
        if (flags & 0x20)
            return;

        Item *p = equip;
        Item *end = equip + 10;
        while (p != end)
        {
            if (p->item_id >= 0)
            {
                int count = inv_count();
                int i = 0;
                while (i < count)
                {
                    if (inv[i].item_id == -1)
                    {
                        inv[i] = *p;
                        p->item_id = -1;
                        break;
                    }
                    ++i;
                }
            }
            ++p;
        }

        unsigned long long must = 0;
        unsigned long long mustnot = 0;
        if ((flags & 0x10) && civilian)
            must = 0x20000000;
        if ((flags & 0x10) && no_helmet)
            mustnot = 0x80000000;

        equip_slot(seed, 4, must, mustnot, -1, -1, -1, (flags >> 0x16) & 1);
        equip_slot(seed, 5, must, mustnot, -1, -1, -1, (flags >> 0x15) & 1);
        equip_slot(seed, 6, must, mustnot, -1, -1, -1, (flags >> 0x14) & 1);
        equip_slot(seed, 7, must, mustnot, -1, -1, -1, (flags >> 0x17) & 1);
        equip_slot(seed, 8, 0, mustnot, -1, -1, -1, (flags >> 0x18) & 1);

        bool ranged = false; // a bow is carried: arrows may follow
        bool crossbow_r = false;
        bool gun = false;
        bool has_arrows = false;
        bool has_bolts = false;
        bool has_bullets = false;
        bool has_shield = false;
        bool pole_arm = false;
        bool melee = false;
        bool shield_ok = false;

        for (int i = 0; i < 4; ++i)
        {
            bool r = false;
            if (i == 0)
            {
                r = equip_slot(seed, 0, 0, mustnot, 0x10, 0x11, -1, (flags >> 0x1a) & 1);
                if (!r)
                    r = equip_slot(seed, 0, 0, mustnot, 8, 9, 10, (flags >> 0x1a) & 1);
                if (r)
                {
                    unsigned char type = (unsigned char)item_kinds[equip[0].item_id].properties;
                    if (type == 8)
                        ranged = true;
                    else if (type == 9)
                        crossbow_r = true;
                    else if (type == 10)
                        shield_ok = true;
                    else if ((unsigned int)(type - 0x10) <= 1u)
                        gun = true;
                    continue;
                }
            }
            if (ranged && !has_arrows)
            {
                r = equip_slot(seed, i, 0, mustnot, 5, -1, -1, true);
                if (r)
                    has_arrows = true;
            }
            if (r)
                continue;
            if (crossbow_r && !has_bolts)
            {
                r = equip_slot(seed, i, 0, mustnot, 6, -1, -1, true);
                if (r)
                    has_bolts = true;
            }
            if (r)
                continue;
            if (gun && !has_bullets)
            {
                r = equip_slot(seed, i, 0, mustnot, 0x12, -1, -1, true);
                if (r)
                    has_bullets = true;
            }
            if (r)
                continue;
            if (!r && shield_ok && !has_shield)
            {
                r = equip_slot(seed, i, 0, mustnot, 7, -1, -1, (flags >> 0x19) & 1);
                if (r)
                    has_shield = true;
            }
            if (r)
                continue;
            if (!r && !pole_arm)
            {
                r = equip_slot(seed, i, 0, mustnot, 4, -1, -1, (flags >> 0x1b) & 1);
                if (r)
                {
                    pole_arm = true;
                    if (!(item_kinds[equip[i].item_id].properties & 0x200000))
                        shield_ok = true;
                }
            }
            if (r)
                continue;
            if (!r && !melee)
            {
                r = equip_slot(seed, i, 0, mustnot, 2, 3, -1, true);
                if (r)
                {
                    melee = true;
                    if (!(item_kinds[equip[i].item_id].properties & 0x200000))
                        shield_ok = true;
                }
                else if (!pole_arm)
                {
                    r = equip_slot(seed, i, 0, mustnot, 4, -1, -1, true);
                    if (r)
                    {
                        pole_arm = true;
                        if (!(item_kinds[equip[i].item_id].properties & 0x200000))
                            shield_ok = true;
                    }
                }
            }
            if (!r)
            {
                r = equip_slot(seed, i, 0, mustnot, 10, -1, -1, false);
                if (r)
                    shield_ok = true;
                else
                {
                    r = equip_slot(seed, i, 0, mustnot, 2, 3, -1, false);
                    if (r)
                    {
                        if (!(item_kinds[equip[i].item_id].properties & 0x200000))
                            shield_ok = true;
                    }
                    else
                    {
                        if (ranged)
                            r = equip_slot(seed, i, 0, mustnot, 5, -1, -1, false);
                        if (!r && crossbow_r)
                            r = equip_slot(seed, i, 0, mustnot, 6, -1, -1, false);
                        if (!r && gun)
                            r = equip_slot(seed, i, 0, mustnot, 0x12, -1, -1, false);
                    }
                }
            }
            if ((flags & 0x10) && !r)
            {
                r = equip_slot(seed, i, 0, mustnot, 10, -1, -1, true);
                if (!r)
                {
                    r = equip_slot(seed, i, 0, mustnot, 2, 3, 4, true);
                    if (r && !(item_kinds[equip[i].item_id].properties & 0x200000))
                        shield_ok = true;
                }
            }
        }
    }

    int inv_count() const
    {
        if (!(flags & 0x10))
            return 0x5a;
        int level = get_skill_level(12);
        int max = skills[12].max_level;
        if (level > max)
            level = max;
        switch (level)
        {
        case 0:
            return 0x1e;
        case 1:
            return 0x24;
        case 2:
            return 0x2a;
        case 3:
            return 0x30;
        case 4:
            return 0x36;
        case 5:
            return 0x3c;
        case 6:
            return 0x42;
        case 7:
            return 0x48;
        case 8:
            return 0x4e;
        case 9:
            return 0x54;
        case 10:
            return 0x60;
        default:
            return 0x60;
        }
    }

    void set_skill_level(int skill, int level)
    {
        if (level < 0)
            level = 0;
        else if (level > skills[skill].max_level)
            level = skills[skill].max_level;

        int max = skills[skill].max_level;
        int current = get_skill_level(skill);
        if (current > max)
            current = max;

        if (current < level)
        {
            if (skill == 0x24)
                health += (float)((level - current) * 2);
        }

        skill_levels[skill / 8] =
            (skill_levels[skill / 8] & ~(0xf << (skill % 8 * 4))) | ((level & 0xf) << (skill % 8 * 4));

        int max_health = strength + 0x23;
        max_health += troop_min(get_skill_level(0x24), skills[0x24].max_level) * 2;
        if (health > (float)max_health)
            health = (float)max_health;
    }

    // WBRE_EQUIV _ZN5Troop14sort_inventoryEv: same compaction, selection and bubble sort; the target reads the slot count through one rodata table load and keeps it in a register, GCC keeps a spill and inlines item_sort_value's rounding without the floorf call
    void sort_inventory()
    {
        int count = inv_count();

        int used = 0;
        while (inv[used].item_id != -1)
        {
            ++used;
            if (used == count)
                break;
        }

        int i = used + 1;
        if (i < count)
        {
            do
            {
                while (inv[i].item_id == -1)
                {
                    ++i;
                    if (i == count)
                        goto compacted;
                }
                inv[used] = inv[i];
                inv[i].item_id = -1;
                ++used;
                ++i;
            } while (i < count);
        }
    compacted:

        if (used > 1)
        {
            int last = used - 1;
            for (int k = 0; k != last; ++k)
            {
                int best = k;
                int j = k + 1;
                while (j != used)
                {
                    if (inv[j].item_id > inv[best].item_id)
                        best = j;
                    else if (inv[j].item_id == inv[best].item_id)
                    {
                        int kind_j = inv[j].item_id < 0 ? 0 : inv[j].kind;
                        int kind_b = inv[best].item_id < 0 ? 0 : inv[best].kind;
                        float price_j = item_modifiers[kind_j].price;
                        float price_b = item_modifiers[kind_b].price;
                        if (price_j > price_b)
                            best = j;
                    }
                    ++j;
                }
                Item tmp = inv[k];
                inv[k] = inv[best];
                inv[best] = tmp;
            }
        }

        for (int pass = 0; pass != count; ++pass)
        {
            for (int k = 0; k + 1 < count; ++k)
            {
                int value_i = item_sort_value(inv[k]);
                int value_n = item_sort_value(inv[k + 1]);
                if (value_i < value_n || (value_i == value_n && inv[k].item_id > inv[k + 1].item_id))
                {
                    Item tmp = inv[k];
                    inv[k] = inv[k + 1];
                    inv[k + 1] = tmp;
                }
            }
        }
    }

    // WBRE_EQUIV _ZN5Troop21raise_attribute_levelEii: register allocation and block layout differ; same clamping and health logic
    void raise_attribute_level(int attribute, int amount)
    {
        int sign = 1;
        if (amount < 0)
        {
            amount = -amount;
            sign = -1;
        }
        if ((unsigned int)attribute > 3)
            return;
        if (amount == 0)
            return;

        int *attribute_ptr = &strength + attribute;
        for (int i = 0; i != amount; i++)
        {
            int value = *attribute_ptr;
            int next = value + sign;
            if ((unsigned int)next >= 0x40)
                continue;

            if (attribute == 2)
            {
                f_2dc += sign;
            }
            else if (attribute == 0)
            {
                if (sign == 1)
                    health += 1.0f;
                else if (sign == -1)
                    health -= 1.0f;
            }
            else
            {
                if (next > 100)
                    next = 100;
                if (next < 0)
                    next = 0;
                *attribute_ptr = next;
                if (value < next && attribute == 1)
                    health += 0.0f;
            }

            if (attribute == 2 || attribute == 0)
            {
                if (next > 100)
                    next = 100;
                if (next < 0)
                    next = 0;
                *attribute_ptr = next;
            }

            int max_health = strength + 0x23;
            max_health += troop_min(get_skill_level(0x24), skills[0x24].max_level) * 2;
            if (health > (float)max_health)
                health = (float)max_health;
        }
    }

  private:
    friend class Game;
    bool f_00; // use the stored name directly instead of its translation key
    char pad_01[7];
    rglString f_08;
    rglString f_a0;
    rglString f_138;
    rglString f_1d0;
    unsigned long long flags; // 0x268 (0x10: hero)
    char pad_270[0x290 - 0x270];
    int strength;                 // 0x290
    int agility;                  // 0x294
    int f_298;                    // 0x298
    int f_29c;                    // 0x29c
    unsigned int skill_levels[6]; // 0x2a0
    float f_2b8[7];               // 0x2b8
    int experience;               // 0x2d4
    float health;                 // 0x2d8
    int f_2dc;                    // 0x2dc
    int f_2e0;                    // 0x2e0
    int f_2e4;                    // 0x2e4
    int level;                    // 0x2e8
    int troop_class;              // 0x2ec
    Item inv[96];                 // 0x2f0..0x5f0 the troop's inventory
    unsigned int gold;            // 0x5f0
    char pad_5f4[0x600 - 0x5f4];
    unsigned long long face_keys[4]; // 0x600 packed face code
    char pad_620[0x680 - 0x620];
    rglString f_680[16];
    char pad_1000[0x1008 - 0x1000];
    Item equip[10]; // 0x1008 the ten equipment slots
    void *f_1058;   // 0x1058
};

inline const rglString *Troop::get_plural_name() const
{
    const rglString *text = language_manager.get_data_text(f_1d0 + rglString("_pl"));
    return text ? text : &f_a0;
}

// WBRE_EQUIV _ZN4Game24setup_slot_troop_overlayERK5TroopRK7rglVec2i: same source; GCC hoists the fallback-pointer move before the null test and inverts the branch polarity of the get_data_text fallback
inline void Game::setup_slot_troop_overlay(const Troop &troop, const rglVec2 &pos, int price)
{
    rgl_window_manager.set_overlay_mesh(0, true);
    rgl_window_manager.set_overlay_mesh_position(pos, 0);
    const rglString *name;
    if (troop.f_00)
        name = &troop.f_08;
    else
    {
        const rglString *translated = language_manager.get_data_text(troop.f_1d0);
        name = translated ? translated : &troop.f_08;
    }
    char buf[0x200];
    rgl_snprintf(buf, sizeof buf, "%s", name->char_p());
    rgl_window_manager.add_overlay_mesh_line(rglString(buf), 0.025f, 0xfff0e0d0, true);
    rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_buying_price")).char_p(), price);
    rgl_window_manager.add_overlay_mesh_line(rglString(buf), 0.021f, 0xffc0b0e0, true);
}

#endif
