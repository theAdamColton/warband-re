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
    char pad_2f0[0x680 - 0x2f0];
    rglString f_680[16];
    char pad_1000[0x1058 - 0x1000];
    void *f_1058;
};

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
