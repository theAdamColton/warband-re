// Agent weapon handling: wielding, equipping and weapon updates.

#include "../../include/agent.h"
#include "../../include/basic_game.h"
#include "../../include/face_generator.h"
#include "../../include/game.h"
#include "../../include/game_script.h"
#include "../../include/item.h"
#define WBRE_NO_MISSION_DELETE_OBJECT_DEF
#include "../../include/mission.h"
#include "../../include/mission_template.h"
#include "../../include/mob_kind.h"
#include "../../include/rgl_random.h"
#include "../rgl/rgl_capsule.h"
#include "../rgl/rgl_entity.h"
#include "../rgl/rgl_mesh_lod.h"
#include "../rgl/rgl_physics_manager.h"
#include "../rgl/rgl_scene.h"
#include "../rgl/rgl_scene_ai_face.h"
#include "../rgl/rgl_sphere.h"

#include <algorithm>
#include <math.h>

#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_keys.h"

// External game state and helper classes touched by set_action_channel; the
// originals live in other translation units. Minimal layouts here are enough
// for the offsets and calls this file uses.

extern Action *actions; // shared action table (0x148-byte entries)

struct Module_ini_options
{
    char pad_0[0x130];
    float armor_soak_factor[3];      // 0x130 against cut, pierce, blunt
    float armor_reduction_factor[3]; // 0x13c against cut, pierce, blunt
    char pad_148[0x184 - 0x148];
    int use_fire_orders; // 0x184 fire orders replace hold-fire orders
    int field_188;       // 0x188
    int field_18c;       // 0x18c nonzero: weapon proficiency slows movement while aiming
    int field_190;       // 0x190 nonzero: alternative athletics/agility speed formula
    int field_194;       // 0x194
    char pad_198[0x1b4 - 0x198];
    int field_1b4; // 0x1b4 nonzero: tighter turn limit while thrusting
    char pad_1b8[0x1d4 - 0x1b8];
    int field_1d4; // 0x1d4 nonzero: on foot, only agents with bit 0 of 0x134 attack
    char pad_1d8[0x1e0 - 0x1d8];
    int field_1e0;   // 0x1e0 nonzero: held defend directions stick longer in some modes
    float field_1e4; // 0x1e4 look turning below which a held lance stays couched
    char pad_1e8[0x22c - 0x1e8];
    float extra_penetration_factor_soak;      // 0x22c
    float extra_penetration_factor_reduction; // 0x230
    char pad_234[0x280 - 0x234];
    int weapon_length_rating; // 0x280 longer melee weapons rate higher for the AI
    char pad_284[0x28c - 0x284];
    int ai_decide_direction_according_to_damage; // 0x28c
};
extern Module_ini_options module_ini_options;

class MPL_event;

class Network_player
{
  public:
    int state; // 0x00 player state (2 = connected)
    char pad_4[0xf512 - 4];
    short score; // 0xf512
    char pad_f514[0x103c8 - 0xf514];

  public:
    void add_event_to_send(const MPL_event &event);
};

class MPL_event
{
  public:
    MPL_event();
    char data[552];
};

class Multiplayer_data
{
  public:
    void set_server_value(const int &, const int &, const int &, const int &, const bool &);
    void edit_server_value_without_update(const int &, const int &, const int &, const int &);

    char pad_0[0x158];
    Network_player players[250]; // 0x158
    char pad_fdb2a8[0xfdb5c8 - 0xfdb2a8];
    long long last_server_update_msec; // 0xfdb5c8 (rgl_cur_msec[2] time)
    char pad_fdb5d0[0xfdb638 - 0xfdb5d0];
    long long predict_movement_window; // 0xfdb638 msec
};
extern Multiplayer_data multiplayer_data;

extern unsigned long rgl_cur_msec[5]; // per timer type

// Global pre-target-agent position table (two floats each for x, y, z).
struct Pre_target_agent_position
{
    rglVec3 pos; // 0x00
    int field_10;
    int field_14;
    int field_18;
    int field_1c; // 0x1c
    int field_20; // 0x20
};
extern Pre_target_agent_position pre_target_agent_position;

// AI detail (called from tick_ai when the agent is alive); defined elsewhere in this TU.
static void tick_ai_detail(Agent *self, const float *dt);
static void handle_pushes_detail(Agent *self);
static void check_musket_detail(Agent *self, Item &item, float dt);

struct Network_manager
{
    char pad_0[4];
    float dead_camera_time; // 0x4 seconds the camera may stay on a dead agent (4)
    char pad_8[0x14 - 0x8];
    int disallow_auto_block; // 0x14 server option: no automatic blocking in multiplayer

  public:
    void get_add_stun_event(MPL_event &event, const float &duration);
    void get_change_class_leader_event(MPL_event &event, const int &class_idx, const int &agent_id);
};
extern Network_manager network_manager;

extern int rgl_HLSL_mode;

// WBRE_EQUIV _ZN5Agent17get_reload_actionERK9Item_kind: logic matches; the shared hand-slot block and case 0x8 are laid out in a different order
void Agent::get_reload_action(const Item_kind &kind)
{
    reload_action = -1;
    if (horse_agent_no == -1)
    {
        if (!module_ini_options.field_188)
        {
            reload_action = 0xb8;
            goto by_kind;
        }
    }
    else
    {
        if (kind.properties & 0x100000)
            goto by_kind;
        if (!module_ini_options.field_188)
        {
            reload_action = 0xb9;
            goto by_kind;
        }
    }
    if (wielded[0] >= 0)
        reload_action = ((item_slot[wielded[0]].cur_ammo & 0xf00) >> 8) + 0x1d9;
by_kind:
    unsigned long long reload_kind = kind.capabilities & 0xf000000000ULL;
    if (!reload_kind)
        return;
    switch (reload_kind)
    {
    case 0x7000000000ULL:
        if (!module_ini_options.field_194)
            reload_action = 0xc4;
        else if (wielded[0] >= 0)
        {
            reload_action = 0xc4;
            if (item_slot[wielded[0]].cur_ammo & 0xf00)
                reload_action = 0x1e3;
        }
        break;
    case 0x8000000000ULL:
        if (!module_ini_options.field_194)
            reload_action = 0xc7;
        else if (wielded[0] >= 0)
            reload_action = ((item_slot[wielded[0]].cur_ammo & 0xf00) >> 8) + 0x1d9;
        break;
    }
}
// Weapon class the AI state forces: melee for states 4, 7 and 8, ranged for
// 5 and 6.
void Agent::get_force_weapon_type(bool *melee, bool *ranged)
{
    *melee = false;
    *ranged = false;
    switch (ai_state)
    {
    case 4:
    case 7:
    case 8:
        *melee = true;
        break;
    case 5:
    case 6:
        *ranged = true;
        break;
    }
}
// WBRE_EQUIV _ZNK5Agent15get_shoot_speedEv: identical instructions except one backward jmp the original's assembler encoded long (5 vs 2 bytes, absorbed by alignment)
// Launch speed of the missile the agent's weapon shoots: the weapon's missile
// speed times sqrt of a draw factor, times 1.2. Bows draw harder with power
// draw (capped at the bow's difficulty + 4) but lose some strength on
// horseback without riding skill and in rain; crossbows gain from their skill
// and suffer the same horseback penalty; thrown weapons are slowed in rain.
float Agent::get_shoot_speed() const
{
    Item item = get_weapon_item(0);
    float speed, factor;
    if (item.item_id < 0)
    {
        factor = 1.0f;
        speed = 10.0f;
    }
    else
    {
        speed = (float)item_kinds[item.item_id].horse_speed;
        int type = item_kinds[item.item_id].properties & 0xff;
        if (type == 8)
        {
            int level = cur_game->troop_get_skill_level(troop_no, 0x21, true);
            int max = item.get_difficulty() + 4;
            if (level > max)
                level = max;
            factor = level * 0.12f + 1.0f;
            if (horse_agent_no != -1)
                factor *= cur_game->troop_get_skill_level(troop_no, 0x17, true) * 0.019 + 0.8f;
            if (cur_mission->weather_mode == 1)
                factor *= 0.9f;
        }
        else if (type == 10)
        {
            factor = cur_game->troop_get_skill_level(troop_no, 0x22, true) * 0.1f + 1.0f;
            if (horse_agent_no != -1)
                factor *= cur_game->troop_get_skill_level(troop_no, 0x17, true) * 0.019f + 0.8f;
        }
        else
        {
            factor = 1.0f;
            if (type == 9 && cur_mission->weather_mode == 1)
                factor = 0.75f;
        }
    }
    return sqrtf(factor) * speed * 1.2f;
}
// Empty both hands.
void Agent::sheath_weapons()
{
    int hand, slot;
    slot = -1;
    hand = 0;
    set_wielded_item(hand, slot);
    slot = -1;
    hand = 1;
    set_wielded_item(hand, slot);
    update_weapons();
}
// A shield with hit points left in one of the weapon slots.
bool Agent::has_shield() const
{
    for (int i = 0; i < 4; i++)
    {
        int id = item_slot[i].item_id;
        if (id >= 0 && (item_kinds[id].properties & 0xff) == 7 && (short)item_slot[i].cur_ammo != 0)
            return true;
    }
    return false;
}
// Hand to wield the weapon in the given slot with: 1 for a shield with hit
// points left (off hand), 0 for a weapon, -1 when it can't be wielded now
// (broken shield, empty thrown stack, two-handed-only or no-horseback item
// while riding).
// WBRE_EQUIV _ZNK5Agent22get_weapon_wield_indexERKiRKb: register allocation differs
int Agent::get_weapon_wield_index(const int &slot, const bool &off_hand) const
{
    if (slot < 0)
        return -1;
    const Item &item = item_slot[slot];
    if (item.item_id < 0)
        return -1;
    unsigned long long props = item_kinds[item.item_id].properties;
    int type = props & 0xff;
    if (type == 7)
    {
        if ((!off_hand || !field_a10) && (horse_agent_no < 0 || !(props & 0x10000000)))
            return (unsigned short)item.cur_ammo == 0 ? -1 : 1;
        return -1;
    }
    if (horse_agent_no >= 0 && (props & 0x10000000))
        return -1;
    if (type != 10)
        return (props >> 22) & 1 ? 0 : -1;
    return item.max_ammo() - (item.cur_ammo & 0xff) < 1 ? -1 : 0;
}
// Whether the agent may pick up the item: it must not be flagged as
// unusable, the troop's relevant attribute or skill must meet the item's
// difficulty, and ammunition needs a matching weapon among the weapon slots.
// WBRE_EQUIV _ZNK5Agent9can_equipERK4Item: block layout differs
bool Agent::can_equip(const Item &item) const
{
    Item_kind &k = item_kinds[item.item_id];
    if (k.properties & 0x2000000000ULL)
        return false;
    const Troop_kind &troop = cur_game->troop_kinds[troop_no];
    int attr;
    int skill;
    k.get_relevant_char_property(attr, skill);
    int level;
    if (attr >= 0)
        level = (&troop.strength)[attr];
    else if (skill >= 0)
    {
        level = troop.get_skill_level(skill);
        if (skills[skill].max_level < level)
            level = skills[skill].max_level;
    }
    else
        level = 0;
    if (level < item.get_difficulty())
        return false;
    unsigned char type = k.properties;
    if (type != 5 && type != 6 && type != 0x12)
        return true;
    for (int i = 0; i < 4; i++)
    {
        int id = item_slot[i].item_id;
        if (id < 0)
            continue;
        unsigned char t = item_kinds[id].properties;
        if (type == 5)
        {
            if (t == 8)
                return true;
        }
        else if (type == 6)
        {
            if (t == 9)
                return true;
        }
        else if ((unsigned char)(t - 16) < 2)
            return true;
    }
    return false;
}
// WBRE_EQUIV _ZNK5Agent18get_weapon_qualityERK4Itemfbb: register allocation and block order differ
float Agent::get_weapon_quality(const Item &item, float dist, bool a, bool b) const
{
    const Item_kind &kind = item_kinds[item.item_id];
    int thrust_type = (kind.thrust_damage >> 8) & 3;
    int swing_type = (kind.swing_damage >> 8) & 3;
    float d0 = item.strike_damage(0);
    float d1 = item.strike_damage(1);
    if (thrust_type != 2 && b && d0 > 1.0f)
        d0 = 0;
    else if (thrust_type != 0)
        d0 *= 1.3f;
    if (swing_type != 2 && b && d1 > 1.0f)
        d1 = 0;
    else if (swing_type != 0)
        d1 *= 1.3f;
    unsigned long long props = kind.properties;
    unsigned int type = props & 0xff;
    if (type - 2 <= 2)
    {
        float q = (d0 > d1 ? d0 : d1) * (float)kind.speed_rating;
        if (module_ini_options.weapon_length_rating)
            q = (float)(kind.missile_len + 80) * 0.005f * q;
        if (a || horse_agent_no >= 0)
            q = ((float)kind.missile_len * 0.01f + 0.5f) * 0.75f * q;
        if (props & 0x200000)
        {
            if ((a || horse_agent_no >= 0) ? dist > 40.0f : dist > 20.0f)
            {
                if (has_shield())
                    q *= 0.3f;
            }
        }
        if (props & 4)
        {
            if (a)
                q *= 3.0f;
            else if (horse_agent_no < 0)
                q *= 0.5f;
        }
        return q;
    }
    if (type - 8 <= 2 || type - 0x10 <= 1)
        return (d0 > d1 ? d0 : d1) * (float)kind.speed_rating;
    return 1.0f;
}
// WBRE_EQUIV _ZNK5Agent22get_weapon_mode_ratingEifbbRb: register allocation and block order differ
float Agent::get_weapon_mode_rating(int mode, float dist, bool a, bool b, bool &keep) const
{
    keep = true;
    float best = 0;
    for (int i = 0; i < 4; i++)
    {
        const Item &item = item_slot[i];
        if (item.item_id < 0)
            continue;
        const Item_kind &kind = item_kinds[item.item_id];
        unsigned long long props = kind.properties;
        unsigned int type = props & 0xff;
        float q;
        bool alt;
        if (mode == 1)
        {
            if (type - 2 <= 2 && (props & 0x400000))
            {
                q = get_weapon_quality(item, dist, a, b);
                alt = false;
            }
            else
            {
                if ((props & 0x20400000) != 0x20400000)
                    continue;
                if (type == 10)
                {
                    int ammo, max_ammo, spent;
                    get_ammo_info(i, ammo, max_ammo, spent);
                    if (ammo <= 0)
                        continue;
                }
                Item next = item;
                next.item_id++;
                q = get_weapon_quality(next, dist, a, b);
                alt = true;
            }
        }
        else if (mode == 2)
        {
            if (!(type - 0x10 <= 1 || type - 8 <= 2))
                continue;
            int ammo, max_ammo, spent;
            get_ammo_info(i, ammo, max_ammo, spent);
            if (ammo <= 0)
                continue;
            if (type == 9 && (props & 0x100000) && horse_agent_no != -1)
                continue;
            q = get_weapon_quality(item, dist, a, b);
            alt = false;
        }
        else if (type == 4 && mode == 3)
        {
            q = get_weapon_quality(item, dist, a, b);
            alt = false;
        }
        else
            continue;
        if (q > best)
        {
            keep = wielded[0] == i && (alternate_mode[i] != 0) == alt;
            best = q;
        }
    }
    if (!keep && wielded[0] == preferred_weapon_slot && preferred_weapon_slot != -1)
        keep = true;
    return best;
}
// The default group class of the agent's troop (0 without one).
static int get_class_detail(const Agent *agent)
{
    if (agent->troop_no < 0)
        return 0;
    return cur_game->troop_kinds[agent->troop_no].troop_class;
}

// WBRE_EQUIV _ZN5Agent15set_weapon_modeEifbb: same reads, branches, calls and order; the target
// keeps its three get_weapon_quality call sites and its two class-helper calls separate (cold
// split) while ours merges the identical rating blocks, so block order, stack slots and the
// mode dispatch layout differ (codegen only)
// Picks the weapon mode (1 one-handed melee, 2 ranged, 3 thrown) the agent keeps and
// wields the best item of that mode in each hand.
void Agent::set_weapon_mode(int mode, float dist, bool a, bool b)
{
    if (weapon_mode == mode && wielded[0] >= 0 && !b)
        return;

    int hit = -1;  // right-hand slot chosen for the mode (-1 none)
    int hit2 = -1; // left-hand slot (bows / thrown weapons) (-1 none)
    long t = group_no_client;
    if (!basic_game.mode)
    {
        if ((unsigned long)t > 7)
            t = 7;
    }
    else if ((unsigned long)t > 250)
        t = 250;
    int g = special_class;
    if (g < 0)
        g = get_class_detail(this);
    Group_orders *o = &(*(Group_orders **)((char *)cur_mission + (t + 0x537) * 32 + 16))[g];
    int ra = o->field_c;
    int rb = module_ini_options.use_fire_orders ? 0 : o->hold_fire;

    float best = -1.0f;
    int rated = 0;
    for (int i = 3; i >= 0; i--)
    {
        const Item &item = item_slot[i];
        if (item.item_id < 0)
            continue;
        const Item_kind &kind = item_kinds[item.item_id];
        // an item only counts when neither of its damages is a blunt one above the
        // threshold, unless the group's order says blunt weapons are fine
        bool ok = ((kind.thrust_damage >> 8) & 3) == 2 || item.strike_damage(0) <= 1;
        if (ok)
            ok = ((kind.swing_damage >> 8) & 3) == 2 || item.strike_damage(1) <= 1;
        if (ra != 2 || ok)
        {
            unsigned long long props = kind.properties;
            unsigned int type = (unsigned char)props;
            if (rb == 0 || (type - 8 > 2 && type - 0x10 > 1))
            {
                if (horse_agent_no < 0 || (props & 0x10000000) == 0)
                {
                    if (mode == 1)
                    {
                        if (type - 2 <= 2 && (props & 0x400000))
                        {
                            float q = get_weapon_quality(item, dist, a, ra == 2);
                            if (q > best)
                            {
                                hit = i;
                                best = q;
                                rated = 1;
                            }
                        }
                        else if ((props & 0x20400000) == 0x20400000)
                        {
                            Item next = item;
                            next.item_id += 1;
                            bool has_ammo = true;
                            if (type == 10)
                            {
                                int ammo, max_ammo, slot;
                                get_ammo_info(i, ammo, max_ammo, slot);
                                has_ammo = ammo > 0;
                            }
                            if (has_ammo)
                            {
                                float q = get_weapon_quality(next, dist, a, ra == 2);
                                if (q > best)
                                {
                                    hit = i;
                                    best = q;
                                    rated = 1;
                                }
                            }
                        }
                    }
                    else if (mode == 2)
                    {
                        if (type - 8 <= 2 || type - 0x10 <= 1)
                        {
                            int ammo, max_ammo, slot;
                            get_ammo_info(i, ammo, max_ammo, slot);
                            if (ammo > 0 && ((props & 0x100000) == 0 || horse_agent_no == -1))
                            {
                                float q = get_weapon_quality(item, dist, a, ra == 2);
                                if (q > best)
                                {
                                    hit = i;
                                    best = q;
                                    rated = 1;
                                }
                            }
                        }
                    }
                    else if (mode == 3 && type == 4)
                    {
                        float q = get_weapon_quality(item, dist, a, ra == 2);
                        if (q > best)
                        {
                            hit = i;
                            best = q;
                            rated = 1;
                        }
                    }
                }
            }
        }
        // a two-handed weapon that is not spent keeps the left hand
        if ((unsigned char)kind.properties == 7 && (int)(unsigned short)item.cur_ammo > 1)
            hit2 = i;
    }

    if (hit != -1)
    {
        if (hit != wielded[0] && rgl_HLSL_mode != 0 && wielded[0] >= 0)
        {
            rglMeta_mesh *meta = (rglMeta_mesh *)entity_ptrs[wielded[0] + 9];
            if (meta)
            {
                int n = meta->num_lods;
                for (int k = 0; k < n; k++)
                {
                    rglMesh *mesh = meta->lods[k].meshes[0];
                    mesh->f_174 = 0;
                    mesh->color = 0xffffffff;
                    if ((mesh->material->flags & 0x700) == 0x700)
                        mesh->sorting_key_valid = false;
                }
            }
        }
        int hand = 0;
        set_wielded_item(hand, hit);
        if (alternate_mode[hit] == rated)
            pre_target_agent_position.field_1c &= ~0x800;
        else
            pre_target_agent_position.field_1c |= 0x800;
    }
    else if (mode == 1 && wielded[0] != -1)
    {
        if (rgl_HLSL_mode != 0 && wielded[0] >= 0)
        {
            rglMeta_mesh *meta = (rglMeta_mesh *)entity_ptrs[wielded[0] + 9];
            if (meta)
            {
                int n = meta->num_lods;
                for (int k = 0; k < n; k++)
                {
                    rglMesh *mesh = meta->lods[k].meshes[0];
                    mesh->f_174 = 0;
                    mesh->color = 0xffffffff;
                    if ((mesh->material->flags & 0x700) == 0x700)
                        mesh->sorting_key_valid = false;
                }
            }
        }
        int hand = 0;
        set_wielded_item(hand, -1);
    }
    if (hit2 != -1)
    {
        int hand = 1;
        set_wielded_item(hand, hit2);
    }
    field_8c04 |= 0x20000;
    weapon_mode = mode;
    field_8bd0 = 0;
    update_weapons();
}

// WBRE_EQUIV _ZN5Agent14update_weaponsEv: r10 instead of r9 for the right-hand item and the HLSL test is scheduled before the wielded[0] load
// Re-derives everything that depends on the wielded weapons: the two-handed
// flag, weapon meshes, haptics and the attack/defend direction timers.
void Agent::update_weapons()
{
    field_a10 = 0;
    int right = get_weapon_item(0).item_id;
    int left = get_weapon_item(1).item_id;
    if ((right >= 0 && (item_kinds[right].properties & 0x200000)) ||
        (horse_agent_no != -1 && left >= 0 && (item_kinds[left].properties & 0x10000000)))
        field_a10 = 1;
    update_weapon_meshes();
    update_haptic_mode();
    field_220 = -20000000.0f;
    field_260 = -20000000.0f;
    if (rgl_HLSL_mode != 0 && wielded[0] >= 0)
    {
        rglMeta_mesh *meta = (rglMeta_mesh *)entity_ptrs[wielded[0] + 9];
        if (meta)
        {
            int n = meta->num_lods;
            for (int i = 0; i < n; i++)
            {
                rglMesh *mesh = meta->lods[i].meshes[0];
                mesh->f_174 = 0;
                mesh->color = 0xffffffff;
                if ((mesh->material->flags & 0x700) == 0x700)
                    mesh->sorting_key_valid = false;
            }
        }
    }
    agent_class = 0;
    field_90a0 = 0;
    defend_msec = rgl_cur_msec[defend_timer_type];
    attack_msec = rgl_cur_msec[attack_timer_type];
}
// WBRE_EQUIV _ZN5Agent20check_update_weaponsEv: written as a loop over the four slots; the target unrolls it with the motion-blur reset duplicated
// Applies the pending weapon requests in agent_flags: bit 9 / 10 empty the
// right / left hand, bits 5..8 wield weapon slot 0..3 in its hand.
void Agent::check_update_weapons()
{
    bool changed = false;
    unsigned int flags = (unsigned int)agent_flags;
    if ((flags & 0x200) && wielded[0] >= 0)
    {
        reset_sword_motion_blur();
        int hand = 0, slot = -1;
        changed = true;
        set_wielded_item(hand, slot);
        flags = (unsigned int)agent_flags;
    }
    if ((flags & 0x400) && wielded[1] >= 0)
    {
        int hand = 1, slot = -1;
        set_wielded_item(hand, slot);
        flags = (unsigned int)agent_flags;
        changed = true;
    }
    if (flags & 0x1e0)
    {
        for (int s = 0; s < 4; s++)
        {
            if (!(flags & (0x20 << s)))
                continue;
            int slot = s;
            bool off = wielded[0] >= 0;
            int hand = get_weapon_wield_index(slot, off);
            if (hand < 0)
                continue;
            if (s != 0)
                reset_sword_motion_blur();
            slot = s;
            changed = true;
            set_wielded_item(hand, slot);
            flags = (unsigned int)agent_flags;
        }
    }
    if (changed)
        update_weapons();
}
// WBRE_EQUIV _ZN5Agent17equip_next_weaponEi: register allocation and block order differ
// Cycles `hand` to the next weapon slot it can wield, skipping slots that
// hold the same item in the same state as the current one. The off hand
// wraps to empty.
void Agent::equip_next_weapon(int hand)
{
    int w[2];
    w[0] = wielded[0];
    w[1] = wielded[1];
    if (hand != 0 && wielded[0] >= 0 && field_a10 != 0)
    {
        w[0] = -1;
        if (w[1] >= 0)
        {
            update_weapons_if_necessary(w);
            return;
        }
    }
    int cur = wielded[hand];
    int i = w[hand];
    bool found;
    int n = 0;
    do
    {
        i = (i + 1) % 4;
        w[hand] = i;
        const Item &a = item_slot[cur];
        const Item &b = item_slot[i];
        if (cur >= 0 && a.item_id >= 0 && a.item_id == b.item_id &&
            ((item_kinds[i].properties & 0xff) != 7 || (short)a.cur_ammo == (short)b.cur_ammo) &&
            a.kind == b.kind)
        {
            found = false;
            if ((item_kinds[a.item_id].properties & 0xff) != 10)
            {
                int left_b = b.max_ammo() - b.b0;
                int left_a = a.max_ammo() - a.b0;
                if (left_a != left_b)
                    goto check;
            }
        }
        else
        {
        check:
            bool main_free = w[0] >= 0;
            found = get_weapon_wield_index(w[hand], main_free) == hand;
        }
        n++;
    } while (n < 4 && !found);
    if (hand != 0 && cur >= i)
        w[hand] = -1;
    else if (!found)
        w[hand] = cur;
    update_weapons_if_necessary(w);
}
// WBRE_EQUIV _ZN5Agent27update_weapons_if_necessaryEPKi: the client-side flag switches are if-chains here (jump tables in the target) and agent_flags is or'd as a qword; loop registers differ
// Switches the wielded slots to want[0] (right hand) and want[1] (left hand)
// if they differ. A multiplayer client only flags the change for the server.
void Agent::update_weapons_if_necessary(const int *want)
{
    if (basic_game.mode == 1)
    {
        if (want[0] != wielded[0])
        {
            int w = want[0];
            if (w == 0)
                agent_flags |= 0x20;
            else if (w == 1)
                agent_flags |= 0x40;
            else if (w == 2)
                agent_flags |= 0x80;
            else if (w == 3)
                agent_flags |= 0x100;
            else if (w == -1)
                agent_flags |= 0x200;
        }
        if (want[1] != wielded[1])
        {
            int w = want[1];
            if (w == 0)
                agent_flags |= 0x20;
            else if (w == 1)
                agent_flags |= 0x40;
            else if (w == 2)
                agent_flags |= 0x80;
            else if (w == 3)
                agent_flags |= 0x100;
            else if (w == -1)
                agent_flags |= 0x400;
        }
        return;
    }
    if (want[0] == wielded[0] && want[1] == wielded[1])
        return;
    if (rgl_HLSL_mode != 0 && wielded[0] >= 0)
    {
        rglMeta_mesh *meta = (rglMeta_mesh *)entity_ptrs[wielded[0] + 9];
        if (meta)
        {
            int n = meta->num_lods;
            for (int i = 0; i < n; i++)
            {
                rglMesh *mesh = meta->lods[i].meshes[0];
                mesh->f_174 = 0;
                mesh->color = 0xffffffff;
                if ((mesh->material->flags & 0x700) == 0x700)
                    mesh->sorting_key_valid = false;
            }
        }
    }
    int hand = 0;
    set_wielded_item(hand, want[0]);
    hand = 1;
    set_wielded_item(hand, want[1]);
    update_weapons();
}
// WBRE_EQUIV _ZN5Agent16try_equip_weaponERKi: block layout differs
// Wields the item in the given slot: wielding the off-hand item again drops
// it (when the off hand is usable), otherwise the item goes to the hand
// chosen by get_weapon_wield_index, clearing the main hand for two-handed
// use.
void Agent::try_equip_weapon(const int &slot)
{
    int w[2] = {wielded[0], wielded[1]};
    int s = slot;
    if (s == w[1] && field_a10 == 0)
        w[1] = -1;
    else if (w[0] != s && item_slot[s].item_id >= 0)
    {
        bool off = w[0] >= 0;
        int sl = s;
        int idx = get_weapon_wield_index(sl, off);
        if (idx >= 0)
        {
            w[idx] = s;
            if (idx != 0 && w[0] >= 0 && field_a10 != 0)
                w[0] = -1;
        }
    }
    update_weapons_if_necessary(w);
}
// WBRE_EQUIV _ZN5Agent35update_cur_weapon_offset_for_lancerEv: the bone switch and the detach loop are laid out differently
// Pushes a couched lance forward in the hand as the couch animation blends in.
void Agent::update_cur_weapon_offset_for_lancer()
{
    int item = get_weapon_item(0).item_id;
    float old_offset = lance_offset;
    if (item < 0 || !cur_mission->agents.is_valid(horse_agent_no) ||
        (unsigned)(action_slot[1].state - 132) > 1 || !(item_kinds[item].properties & 0x40000000))
        lance_offset = 0.0f;
    else
    {
        float blend = input->skeleton->pose->blend / 0.1f;
        if (blend >= 1.0f)
            blend = 1.0f;
        float offset = item_kinds[item].missile_len * 0.01f * 0.18f;
        if (offset >= 0.5f)
            offset = 0.5f;
        lance_offset = offset * blend;
    }
    if (old_offset == lance_offset || wielded[0] < 0 || !entity_ptrs[wielded[0] + 9])
        return;
    unsigned long long props = item_kinds[item].properties;
    int bone;
    switch (props & 0xf00)
    {
    case 0:
        switch (props & 0xff)
        {
        case 2:
        case 3:
        case 4:
        case 9:
        case 10:
        case 16:
        case 17:
            bone = 19;
            break;
        case 8:
            bone = 14;
            break;
        case 7:
            bone = 12;
            break;
        default:
            bone = -1;
        }
        break;
    case 0x100:
        bone = 14;
        break;
    case 0x200:
        bone = 19;
        break;
    case 0x300:
        bone = 12;
        break;
    default:
        bone = -1;
    }
    rglMatrix_frame frame = item_kinds[item].get_weapon_frame();
    frame.o.y += lance_offset;
    rglMeta_mesh *mm = (rglMeta_mesh *)entity_ptrs[wielded[0] + 9];
    rglSkeleton *skel = input->skeleton;
    if (mm)
    {
        std::vector<rglMeta_mesh *>::iterator it =
            std::remove(skel->meta_meshes.begin(), skel->meta_meshes.end(), mm);
        if (it != skel->meta_meshes.end())
            skel->meta_meshes.erase(it, skel->meta_meshes.end());
        else
            for (int i = 0; i < skel->num_bones; i++)
            {
                std::vector<rglMeta_mesh *> &v = skel->bones[i].meta_meshes;
                it = std::remove(v.begin(), v.end(), mm);
                if (it != v.end())
                {
                    v.erase(it, v.end());
                    break;
                }
            }
    }
    mm->frame = frame;
    skel->bones[bone].meta_meshes.push_back(mm);
}
