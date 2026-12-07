// Agent item, ammo and shield queries.

#include "../../include/agent.h"
#include "../../include/basic_game.h"
#include "../../include/face_generator.h"
#include "../../include/game.h"
#include "../../include/game_script.h"
#include "../../include/item.h"
#include "../../include/language_manager_text.h"
#include "../../include/rgl_window_manager.h"
#include "../rgl/rgl_snprintf.h"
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
    char pad_148[0x154 - 0x148];
    int dropped_item_lifetime; // 0x154 seconds a dropped item instance lives (180)
    char pad_158[0x188 - 0x158];
    int field_188; // 0x188
    int field_18c; // 0x18c nonzero: weapon proficiency slows movement while aiming
    int field_190; // 0x190 nonzero: alternative athletics/agility speed formula
    int field_194; // 0x194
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

// Result of rgl_intersect_bodies.
class rglIntersection
{
  public:
    rglVec3 normal; // 0x00
    char pad_10[0x30 - 0x10];
};

int rgl_intersect_bodies(rglBody_part const *a, rglBody_part const *b, int count, rglIntersection *out);
void world_raycast_closest(const rglVec3 &from, const rglVec3 &to, rglBody_part **part, rglEntity **entity);

int Agent::get_currently_being_used_item_id() const
{
    return used_item_id;
}
// Total weight carried. Ammo counts by the share still left; a shield counts
// only while it has hit points, and with two or more such shields each counts
// a further four times its weight.
// WBRE_EQUIV _ZNK5Agent22calculate_encumberanceEv: the inlined Item::max_ammo (itself WIP) puts its bonus path out of line and hoists the result move
float Agent::calculate_encumberance() const
{
    float total = 0.0f;
    int num_shields = 0;
    for (int i = 0; i < 8; i++)
    {
        const Item &item = item_slot[i];
        if (item.item_id < 0)
            continue;
        const Item_kind &kind = item_kinds[item.item_id];
        int type = kind.properties & 0xff;
        float weight = kind.weight;
        if (type == 10 || type == 18 || type == 5 || type == 6)
        {
            int max = item.max_ammo();
            weight *= (float)(max - (item.cur_ammo & 0xff)) / (float)max;
        }
        else if (type == 7)
        {
            if (item.cur_ammo & 0xffff)
                num_shields++;
            else
                weight = 0.0f;
        }
        total += weight;
    }
    if (num_shields > 1)
    {
        for (int i = 0; i < 8; i++)
        {
            const Item &item = item_slot[i];
            if (item.item_id < 0)
                continue;
            const Item_kind &kind = item_kinds[item.item_id];
            if ((kind.properties & 0xff) == 7)
                total += (item.cur_ammo & 0xffff) ? kind.weight * 4.0f : 0.0f;
        }
    }
    return total;
}
// The shield carried on the back: the last shield slot that is not the one
// held in the off hand and still has more than 10 hit points; item -1 if none.
Item Agent::get_shield_on_back() const
{
    for (int i = 3; i >= 0; i--)
    {
        if (item_slot[i].item_id >= 0 && item_slot[i].type() == 7 && !(wielded[1] == i && field_a10 == 0) &&
            (unsigned short)item_slot[i].cur_ammo > 10)
            return item_slot[i];
    }
    Item none;
    none.item_id = -1;
    none.cur_ammo = 0;
    return none;
}
// WBRE_EQUIV _ZN5Agent11refill_ammoEi: the inlined Item::refill type test becomes a bit test (target: range tests) and the max_hitpoints modifier switch is threaded differently
void Agent::refill_ammo(int)
{
    for (int i = 0; i < 4; i++)
    {
        Item &item = item_slot[i];
        if (item.item_id >= 0)
        {
            unsigned long long props = item_kinds[item.item_id].properties;
            int t = props & 0xff;
            if ((t == 10 || t == 18 || t == 5 || t == 6) && !(props & (1ULL << 34)))
                item.refill(0);
        }
    }
}
// WBRE_EQUIV _ZNK5Agent19get_weapon_item_refEi: GCC shares the slot address as (slot + 0x134) * 8 + 4 and if-converts the off-hand test (target: two leas at +0x9a4, no cmov)
// The item slot held in a hand, or null when the hand is empty (or it is
// the off hand and field_a10 disables it).
const Item *Agent::get_weapon_item_ref(int hand) const
{
    int slot = wielded[hand];
    const Item *item = 0;
    if (slot >= 0 && item_slot[slot].item_id >= 0)
    {
        if (hand == 0)
            item = &item_slot[slot];
        else if (field_a10 == 0)
            item = &item_slot[slot];
    }
    return item;
}
// WBRE_EQUIV _ZN5Agent19get_weapon_item_refEi: GCC inlines the const overload here (the target tail-jumps to it)
const Item *Agent::get_weapon_item_ref(int hand)
{
    return static_cast<const Agent *>(this)->get_weapon_item_ref(hand);
}
// WBRE_EQUIV _ZNK5Agent15get_weapon_itemEi: only the inlined get_weapon_item_ref address form differs ((slot + 0x134) * 8 + 4 vs +0x9a0)
// The item in a hand; for a slot in alternate mode, the item's alternative
// kind (the next item kind). item_id is -1 when the hand is empty.
Item Agent::get_weapon_item(int hand) const
{
    Item item;
    item.item_id = -1;
    const Item *ref = get_weapon_item_ref(hand);
    if (ref)
    {
        item.item_id = ref->item_id;
        item.cur_ammo = ref->cur_ammo;
        if (item.item_id >= 0 && alternate_mode[wielded[hand]] &&
            (item_kinds[item.item_id].properties & 0x20000000))
            item.item_id++;
    }
    return item;
}
// WBRE_EQUIV _ZN5Agent14get_total_ammoEv: loop pointer should be based at cur_ammo, and a zero (not n) reaches the sum when max_ammo is 0, 212 vs 207 bytes
// Ammo left in the ranged-ammo slots (types 5, 6, 10, 18).
int Agent::get_total_ammo()
{
    int total = 0;
    for (int i = 0; i < 4; i++)
    {
        Item &item = item_slot[i];
        if (item.item_id >= 0)
        {
            int t = item_kinds[item.item_id].properties & 0xff;
            if (t == 10 || t == 5 || t == 6 || t == 18)
                total += item.max_ammo() - item.b0;
        }
    }
    return total;
}
int Agent::get_wielded_item(const int &hand) const
{
    return wielded[hand];
}
int Agent::get_weapon_item_props(int hand) const
{
    Item item = get_weapon_item(hand);
    if (item.item_id < 0)
        return 0;
    return (int)item_kinds[item.item_id].properties;
}
// WBRE_EQUIV _ZN5Agent8set_ammoERKiS1_: same totals and refills; the inlined max_ammo/refill/max_hitpoints copies are laid out differently from the original
// Refills or empties the weapon slots holding the given ammo item until the
// agent carries `amount` of it in total.
void Agent::set_ammo(const int &item_id, const int &amount)
{
    int total = 0;
    for (int i = 0; i < 4; i++)
        if (item_slot[i].item_id == item_id)
            total += item_slot[i].max_ammo() - (item_slot[i].cur_ammo & 0xff);
    for (int i = 0; i < 4; i++)
    {
        if (amount == total)
            return;
        if (item_slot[i].item_id == item_id)
        {
            int need = amount - total;
            total -= item_slot[i].max_ammo() - (item_slot[i].cur_ammo & 0xff);
            item_slot[i].refill(need);
            total += item_slot[i].max_ammo() - (item_slot[i].cur_ammo & 0xff);
        }
    }
}
// Hit points of the shield in the given slot (-1: the off hand's), as
// (current, maximum); -1 for both when there is no shield there.
// WBRE_EQUIV _ZNK5Agent15get_shield_infoEiRiS0_: the modifier switch is a compare chain, not a jump table
void Agent::get_shield_info(int slot, int &hp, int &max_hp) const
{
    if (slot == -1)
        slot = wielded[1];
    hp = -1;
    max_hp = -1;
    if (slot < 0)
        return;
    const Item &item = item_slot[slot];
    if (item.item_id < 0)
        return;
    const Item_kind &k = item_kinds[item.item_id];
    if ((unsigned char)k.properties != 7)
        return;
    int max = k.hit_points;
    if (max != 0)
    {
        // Same modifier adjustment as Item::max_hitpoints.
        int m = item.kind;
        if (m == 1)
            max -= 56;
        else if (m == 5)
            max -= 26;
        else if (m == 0x12)
            max += 10;
        else if (m == 0x19)
            max += 47;
        else if (m == 0x1b)
            max += 83;
        else if (m == 0x1d)
            max += 155;
        else if (m == 0x20)
            max += 5;
        if (max < 1)
            max = 1;
    }
    max_hp = max;
    hp = (unsigned short)item.cur_ammo;
}
// Finds the ammunition for the weapon in slot (default: the right hand) among
// the four weapon slots: returns the first matching stack (or one still
// holding ammo if none counted so far has any), its slot in ammo_slot, and the
// total ammo left and capacity. Without a match, the weapon's default ammo.
// WBRE_WIP _ZNK5Agent13get_ammo_infoEiRiS0_S0_: fails gate --seed 0xedf5d67366da9148 (run #1): return (i64) differs: target=0xcafe0004ffffffff vs ours=0xffffffff; was EQUIV: code layout differs; on the no-weapon early return the uninitialised cur_ammo half of the result is a stale register in the target
Item Agent::get_ammo_info(int slot, int &ammo, int &max_ammo, int &ammo_slot) const
{
    ammo_slot = -1;
    if (slot == -1)
        slot = wielded[0];
    ammo = -1;
    max_ammo = -1;
    Item result;
    result.item_id = -1;
    if (slot < 0 || item_slot[slot].item_id < 0)
        return result;
    Item_kind &weapon = item_kinds[item_slot[slot].item_id];
    unsigned char type = weapon.properties;
    if ((unsigned char)(type - 8) < 3 || (unsigned char)(type - 16) < 2)
    {
        ammo = 0;
        max_ammo = 0;
        for (int i = 0; i < 4; i++)
        {
            const Item &it = item_slot[i];
            if (it.item_id < 0)
                continue;
            char wtype = item_kinds[item_slot[slot].item_id].properties;
            char atype = item_kinds[it.item_id].properties;
            bool ok;
            if (wtype == 8)
                ok = atype == 5;
            else if (wtype == 9)
                ok = atype == 6;
            else if (wtype == 16 || wtype == 17)
                ok = atype == 18;
            else
                ok = it.item_id == item_slot[slot].item_id && wtype == 10;
            if (!ok)
                continue;
            if (ammo_slot == -1 || (ammo == 0 && it.max_ammo() != it.b0))
            {
                result = it;
                ammo_slot = i;
            }
            ammo += it.max_ammo() - it.b0;
            max_ammo += it.max_ammo();
        }
        if (result.item_id != -1)
            return result;
    }
    Item def;
    def.item_id = 0;
    def.cur_ammo = 0;
    def.assign_item_kind(weapon.get_default_ammo_item_id());
    return def;
}
// Switches the scene prop the agent is using, firing the props' "stop use"
// (-48) and "use" (-47) triggers outside of server hosting mode.
void Agent::set_currently_being_used_item_id(const int &id)
{
    if (basic_game.mode != 1)
    {
        int old = used_item_id;
        if (old != id)
        {
            if (cur_mission->mission_objects.is_valid(old))
            {
                Mission_object &mo = cur_mission->mission_objects[old];
                basic_game.trigger_params[0] = no;
                basic_game.trigger_params[1] = old;
                mob_kinds[mo.sub_kind_no].triggers.tick(-48);
            }
            if (cur_mission->mission_objects.is_valid(id))
            {
                Mission_object &mo = cur_mission->mission_objects[id];
                basic_game.trigger_params[0] = no;
                basic_game.trigger_params[1] = id;
                mob_kinds[mo.sub_kind_no].triggers.tick(-47);
            }
        }
    }
    used_item_id = id;
}
// Whether the agent is close enough to use scene prop instance_no: its eyes
// must be within 2.7 m of the prop's body, the prop usable and unoccupied, and
// for the player nothing may stand in the way of the prop's centre.
// WBRE_EQUIV _ZN5Agent12can_use_itemEi: the rider eye height is inlined here; the original calls a local copy of get_eye_height's human branch
bool Agent::can_use_item(int instance_no)
{
    Mission_object &obj = cur_mission->mission_objects[instance_no];
    rglEntity *entity = obj.entity;
    if (!entity)
        return false;
    rglBody_part *body = (rglBody_part *)entity->f_a8;
    if (!body)
        return false;
    rglVec3 eye = position;
    if (type == 0)
    {
        if (cur_mission->agents.is_valid(horse_agent_no))
            eye.z += height_scale * 1.5f + cur_mission->agents[horse_agent_no].height_scale * 0.9f;
        else
            eye.z += height_scale * 1.5f;
    }
    else
        eye.z += height_scale * 1.5f;
    rglSphere sphere(eye, 2.7f);
    rglIntersection isect;
    bool disabled = entity->body_parts.size() == 0 || (entity->body_parts[0]->flags & 2);
    int hit = rgl_intersect_bodies(&sphere, body, 1, &isect);
    if (disabled || !hit || cur_mission->check_scene_prop_instance_has_someone_on_it(instance_no))
        return false;
    if ((mob_kinds[obj.sub_kind_no].flags_98 & 0xb) == 0 && no == cur_mission->player_agent_no)
    {
        rglBody_part *hit_part = 0;
        rglEntity *hit_entity = 0;
        rglVec3 &lo = *((rglBody_part *)obj.entity->f_a8)->box_min();
        rglVec3 &hi = *((rglBody_part *)obj.entity->f_a8)->box_max();
        rglVec3 centre;
        centre.y = (hi.y + lo.y) * 0.5f;
        centre.z = (hi.z + lo.z) * 0.5f;
        centre.x = (hi.x + lo.x) * 0.5f;
        world_raycast_closest(eye, centre, &hit_part, &hit_entity);
        return (hit_entity == 0 || obj.entity == hit_entity) && hit_part == 0;
    }
    return true;
}

// WBRE_EQUIV _ZN5Agent13drop_item_auxERKiRKf: same guards, trigger_params stores, -54 trigger pass and slot reset; codegen only differs (this/slot swap r14/r13 vs r13/rbp, the ground-height slot at rsp+0x10 vs +0x18, inverted cmov in the trigger rounding, rotated dispatch: 1557 vs 1524 bytes)
// Drops the item in `slot`: a scene-prop instance appears at the agent's feet
// (scattered by `force` when it is positive), the -54 triggers fire and the
// slot is emptied.
void Agent::drop_item_aux(const int &slot, const float &force)
{
    rglMatrix_frame frame = *(rglMatrix_frame *)((char *)this + 0x88);
    float height;
    rglQuad *quad;
    cur_mission->scene->get_ground_height_at(frame.o, height, quad);
    frame.o.z = height + 0.1f;
    if (force > 0.0f)
    {
        float ry = (float)(vc_rand() % 15817) / 15817.0f - 0.5f;
        float rx = (float)(vc_rand() % 15817) / 15817.0f - 0.5f;
        float length = sqrtf(ry * ry + rx * rx + 0.0f);
        float dx, dy, dz;
        if (length > 1e-10f)
        {
            float scale = 1.0f / length;
            dy = ry * scale;
            dx = rx * scale;
            dz = 0.0f * scale;
        }
        else
        {
            dx = 0.0f;
            dy = 1.0f;
            dz = 0.0f;
        }
        if (force != 1.0f)
        {
            dx *= force;
            dy *= force;
            dz *= force;
        }
        frame.o.x += dx;
        frame.o.y += dy;
        frame.o.z += dz;
    }

    int owner = -1;
    const int meta_type = 6;
    float lifetime = (float)module_ini_options.dropped_item_lifetime;
    int no = cur_mission->add_mission_object(meta_type, item_slot[slot].item_id, item_slot[slot].cur_ammo,
                                             frame, owner, lifetime);
    if (basic_game.mode != 1)
    {
        basic_game.trigger_params[0] = this->no;
        basic_game.trigger_params[1] = item_slot[slot].item_id;
        basic_game.trigger_params[2] = no;
        Mission_template &mt = mission_templates[cur_mission->mission_template_no];
        for (int i = 0; i < mt.num_triggers; i++)
        {
            Mission_trigger &t = mt.triggers[i];
            if (t.status == 2)
            {
                float elapsed =
                    (float)(long long)(rgl_cur_msec[t.rearm_timer_type] - t.rearm_msec) / 100000.0f;
                if (!(elapsed >= t.rearm_interval))
                    continue;
                t.status = 0;
                t.check_msec = rgl_cur_msec[t.check_timer_type];
            }
            if (t.status == 0)
            {
                float interval = t.check_interval;
                if (!(interval <= -0.1f))
                    continue;
                float floored = floorf(interval);
                int id = (int)floored + 1;
                if (interval - floored <= 0.5f)
                    id = (int)floored;
                if (id != -54)
                    continue;
                if (t.conditions.run(id))
                {
                    t.status = 2;
                    t.rearm_msec = rgl_cur_msec[t.rearm_timer_type];
                    t.consequences.run(id);
                    continue;
                }
            }
            if (t.status == 1)
            {
                float elapsed =
                    (float)(long long)(rgl_cur_msec[t.delay_timer_type] - t.delay_msec) / 100000.0f;
                if (!(elapsed >= t.delay))
                    continue;
                t.status = 2;
                t.rearm_msec = rgl_cur_msec[t.rearm_timer_type];
                t.consequences.run(-54);
            }
        }
    }

    item_slot[slot].item_id = -1;
    int hand = wielded[0];
    item_slot[slot].cur_ammo = 0;
    alternate_mode[slot] = 0;
    item_slot_flag[slot] = 0;
    if (rgl_HLSL_mode != 0 && hand >= 0)
    {
        rglMeta_mesh *meta_mesh = (rglMeta_mesh *)entity_ptrs[hand + 9];
        if (meta_mesh != 0)
        {
            int num = meta_mesh->num_lods;
            for (int i = 0; i < num; i++)
            {
                rglMesh *mesh = meta_mesh->lods[i].meshes[0];
                mesh->f_174 = 0;
                mesh->color = 0xffffffff;
                if ((mesh->material->flags & 0x700) == 0x700)
                    mesh->sorting_key_valid = false;
            }
        }
    }
    if (hand == slot)
    {
        int empty = -1;
        set_wielded_item(0, empty);
    }
    if (wielded[1] == slot)
    {
        int empty = -1;
        set_wielded_item(1, empty);
    }
}

// WBRE_EQUIV _ZN5Agent9drop_itemERKiS1_: same reads, calls and order (the player message, the type dispatch, the same-slot guard and the contained-item sweep); only codegen differs (GCC hoists the max_ammo load and floorf rounding above the type dispatch, grows the frame to 0x4a8 and rotates the dispatch: 1940 vs 1807 bytes)
// Item kinds that hold other kinds: 8 carries 5, 9 carries 6 and 0x10/0x11
// carry 0x12.
void Agent::drop_item(const int &slot, const int &count)
{
    Item &item = item_slot[slot];
    if (no == cur_mission->player_agent_no)
    {
        char name[0x100];
        item.get_name(name);
        char line[0x200];
        {
            rglString id("ui_dropping");
            rgl_snprintf(line, 0x200, language_manager.get_text(id).char_p(), name);
        }
        rglString text(line);
        int color = -1;
        bool flag = false;
        rgl_window_manager.post_message_line(text, color, flag);
    }

    int type = item_kinds[item.item_id].properties & 0xff;
    bool holds_other_kinds = type == 8 || type == 9 || type == 0x10 || type == 0x11;
    if (type == 2 || type == 3 || type == 4 || holds_other_kinds)
        drop_item_aux(slot, 0.0f);
    else if (type == 7 && (unsigned short)item.cur_ammo > 1)
        drop_item_aux(slot, 0.0f);
    else if ((item.cur_ammo & 0xff) < item.max_ammo())
        drop_item_aux(slot, 0.0f);

    if (!holds_other_kinds || count == type)
        return;
    for (int i = 0; i < 4; i++)
    {
        if (i == slot)
            continue;
        int other = item_slot[i].item_id;
        if (other < 0)
            continue;
        if ((item_kinds[other].properties & 0xff) == type)
            return;
    }
    for (int i = 0; i < 4; i++)
    {
        int other = item_slot[i].item_id;
        if (other < 0)
            continue;
        int other_type = item_kinds[other].properties & 0xff;
        if (type == 8)
        {
            if (other_type == 5)
                drop_item_aux(i, 1.0f);
        }
        else if (type == 9)
        {
            if (other_type == 6)
                drop_item_aux(i, 1.0f);
        }
        else if ((unsigned int)(type - 0x10) <= 1)
        {
            if (other_type == 0x12)
                drop_item_aux(i, 1.0f);
        }
    }
}
