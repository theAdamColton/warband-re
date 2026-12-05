// Agent blow handling: strikes, damage, parries and stun.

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
    char pad_148[0x188 - 0x148];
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

// Movement-flag bit for an attack direction (thrust, right, left, overhead).
int Agent::attack_dir_to_movement_flag(const int &dir) const
{
    switch (dir)
    {
    case 0:
        return 0x1000;
    case 1:
        return 0x400;
    case 2:
        return 0x200;
    case 3:
        return 0x800;
    }
    return -1;
}
// Movement-flag bit for a defend direction (thrust, right, left, overhead).
int Agent::defend_dir_to_movement_flag(const int &dir) const
{
    switch (dir)
    {
    case 0:
        return 0x10000;
    case 1:
        return 0x4000;
    case 2:
        return 0x2000;
    case 3:
        return 0x8000;
    }
    return -1;
}
// Kill message icon for a blow with its weapon: 2 bare hands, 0 a headshot by
// a thrown/ranged weapon (or a horse hit in the neck), else by the weapon kind
// and damage type, a couched lance 1; overridden by the item's own icon bits.
// WBRE_EQUIV _ZNK5Agent19fill_blow_kill_infoER4Blow: block layout differs
void Agent::fill_blow_kill_info(Blow &blow) const
{
    blow.kill_info = -1;
    if (blow.item_kind < 0)
    {
        blow.kill_info = 2;
        return;
    }
    const Item_kind &kind = item_kinds[blow.item_kind];
    unsigned long long props = kind.properties;
    int t = props & 0xff;
    if ((t >= 8 && t <= 10) || t == 16 || t == 17)
    {
        if (type == 1 ? blow.bone == 7 : type == 0 && blow.bone == 9)
        {
            blow.kill_info = 0;
            return;
        }
        if (t == 8)
            blow.kill_info = 4;
        else if (t == 9)
            blow.kill_info = 5;
        else if (t == 17)
            blow.kill_info = 11;
        else if (t == 16)
            blow.kill_info = 10;
        else if (t == 10)
        {
            unsigned int ranged = kind.capabilities & 0xff000;
            if (ranged == 0x30000)
                blow.kill_info = 6;
            else if (ranged == 0x20000)
                blow.kill_info = 7;
            else if (ranged == 0x40000)
                blow.kill_info = 8;
            else if (ranged == 0x10000)
                blow.kill_info = 9;
        }
    }
    else if (t == 2)
    {
        int dt = (kind.thrust_damage >> 8) & 3;
        if (dt == 1 || dt == 2)
            blow.kill_info = 16;
        else if (dt == 0 && (props & 0x4000000))
            blow.kill_info = 14;
        else
            blow.kill_info = 12;
    }
    else if (t == 3)
    {
        int dt = (kind.thrust_damage >> 8) & 3;
        if (dt == 2)
            blow.kill_info = 19;
        else if (dt == 1)
            blow.kill_info = 18;
        else if (dt == 0 && (props & 0x4000000))
            blow.kill_info = 15;
        else
            blow.kill_info = 13;
    }
    else if (t == 4)
    {
        if (blow.attacker_agent_no >= 0)
        {
            const Agent &attacker = cur_mission->agents[blow.attacker_agent_no];
            if (attacker.is_charging() && attacker.horse_agent_no >= 0)
            {
                blow.kill_info = 1;
                goto icon;
            }
        }
        blow.kill_info = 17;
    }
icon:
    if (props & 0x700000000000000ULL)
    {
        blow.kill_info = ((props >> 56) & 7) + 19;
        return;
    }
    if (blow.kill_info == -1)
        blow.kill_info = 0;
}
// Reaction action to the last blow, by where it came from (behind, from the
// side we turn away from or towards, front), the bone hit (9 head, 0/7 body,
// 1-6 limbs, else other) and its strength (0 light, 1 medium, 2 heavy).
// WBRE_EQUIV _ZN5Agent18get_striked_actionEi: block order of the per-bone returns differs (same size, 1090 bytes)
int Agent::get_striked_action(int strength)
{
    rglVec3 attacker_pos;
    int attacker = last_blow.attacker_agent_no;
    if (cur_mission->agents.is_valid(attacker))
        attacker_pos = cur_mission->agents[attacker].position;
    else
    {
        attacker_pos.x = 0.0f;
        attacker_pos.y = 0.0f;
        attacker_pos.z = 0.0f;
    }
    if ((attacker_pos.x - position.x) * facing.x + (attacker_pos.y - position.y) * facing.y +
            (attacker_pos.z - position.z) * facing.z >
        0.0f)
    {
        const rglVec3 &dir = last_blow.dir;
        int bone = last_blow.bone;
        if (dir.x * body_dir.x + dir.y * body_dir.y + dir.z * body_dir.z > 0.5f)
        {
            if (bone == 9)
                return strength == 2 ? 417 : strength == 1 ? 401 : 385;
            if (bone == 0 || bone == 7)
                return strength == 2 ? 424 : strength == 1 ? 409 : 393;
            if ((unsigned)(bone - 1) < 6)
                return strength == 2 ? 424 : strength == 1 ? 413 : 397;
            return strength == 2 ? 421 : strength == 1 ? 405 : 389;
        }
        if (dir.x * -body_dir.x + dir.y * -body_dir.y + dir.z * -body_dir.z > 0.5f)
        {
            if (bone == 9)
                return strength == 2 ? 416 : strength == 1 ? 400 : 384;
            if (bone == 0 || bone == 7)
                return strength == 2 ? 423 : strength == 1 ? 408 : 392;
            if ((unsigned)(bone - 1) < 6)
                return strength == 2 ? 423 : strength == 1 ? 412 : 396;
            return strength == 2 ? 420 : strength == 1 ? 404 : 388;
        }
        if (bone == 9)
            return strength == 2 ? 418 : strength == 1 ? 402 : 386;
        if (bone == 0 || bone == 7)
            return strength == 2 ? 425 : strength == 1 ? 410 : 394;
        if ((unsigned)(bone - 1) < 6)
            return strength == 2 ? 425 : strength == 1 ? 414 : 398;
        return strength == 2 ? 422 : strength == 1 ? 406 : 390;
    }
    int bone = last_blow.bone;
    if (bone == 9)
        return strength == 2 ? 419 : strength == 1 ? 403 : 387;
    if (bone == 0 || bone == 7)
        return strength == 2 ? 426 : strength == 1 ? 411 : 395;
    if ((unsigned)(bone - 1) < 6)
        return strength == 2 ? 426 : strength == 1 ? 415 : 399;
    return strength == 2 ? 426 : strength == 1 ? 407 : 391;
}
int Agent::attack_control_to_attack_dir(unsigned int control) const
{
    if (control & 0x1000)
        return 0;
    if (control & 0x800)
        return 3;
    if (control & 0x200)
        return 2;
    return (control >> 10) & 1;
}
void Agent::check_musket_behaviour(int hand, Item &item, float p3, float p4, float p5)
{
    if (!module_ini_options.field_188 || hand != 9 || !(p4 < p5))
        return;
    check_musket_detail(this, item, p3);
}
// Musket-ready: actions 0xb6 and 0xc2 (bits 0 and 12 of the 0x9001 mask,
// offset from 0xb6).
int Agent::is_musket_ready_action(const int &action) const
{
    if ((unsigned)(action - 0xb6) < 0x10)
    {
        long long v = 1LL << (action - 0xb6);
        return (v & 0x9001LL) != 0;
    }
    return false;
}
// Record a blow: clamp damage to 1000, compute damage if the flag is set,
// and store the blow if it is more severe than the last one recorded.
// WBRE_WIP _ZNK5Agent19compute_blow_damageER4Blow: instruction scheduling of the three random rolls and the armour-index zero differ (487 vs 500 insns) [demoted seed=0x925a5e5de96ab015: run #76 (m1:0x600008c=0): call #2 differs: target=_ZN11rglSkeleton12setup_framesEv((72057594138591232,)) vs ours=sqrtf((]
// Armour soak and reduction for a blow: fills in the absorbed amount and the
// remaining damage (severity). A missile hitting a shield carried on the back
// adds the shield's armour.
void Agent::compute_blow_damage(Blow &blow) const
{
    int idx = 0;
    float raw = blow.damage;
    float armor_val;
    if (type == 1)
        armor_val = (float)armor[1];
    else
    {
        if (blow.bone != 9)
            idx = (unsigned)(blow.bone - 1) < 6 ? 2 : 1;
        armor_val = (float)armor[idx];
        if (type == 0)
        {
            Item shield = get_shield_on_back();
            if (shield.item_id >= 0 && blow.valid)
            {
                const Item_kind &kind = item_kinds[shield.item_id];
                rglMatrix_frame holster;
                int bone, flags;
                kind.get_holster_frame(holster, bone, flags);
                rglSkeleton *sk = input->skeleton;
                if (!sk->frames_valid)
                    sk->setup_frames();
                rglMatrix_frame bone_frame = sk->bones[bone].frame;
                rglMatrix_frame local = bone_frame.transform_to_parent(holster);
                rglMatrix_frame world = frame.transform_to_parent(local);
                world.rot_s.normalize();
                world.rot_f.normalize();
                world.rot_u.normalize();
                const rglTrueVec3 &d = blow.missile_dir;
                if (world.rot_u.x * d.x + world.rot_u.y * d.y + world.rot_u.z * d.z < -0.5f)
                {
                    const rglTrueVec3 &c = blow.missile_pos;
                    float p1x = c.x + d.x * 4.0f;
                    float p1y = c.y + d.y * 4.0f;
                    float p1z = c.z + d.z * 4.0f;
                    float p0x = c.x - d.x * 4.0f;
                    float p0y = c.y - d.y * 4.0f;
                    float p0z = c.z - d.z * 4.0f;
                    float dx = p1x - p0x;
                    float dy = p1y - p0y;
                    float dz = p1z - p0z;
                    float len = sqrtf(dx * dx + dy * dy + dz * dz);
                    float n = sqrtf(dx * dx + dy * dy + dz * dz);
                    if (n > 0.0f)
                    {
                        float inv = 1.0f / n;
                        dx *= inv;
                        dy *= inv;
                        dz *= inv;
                    }
                    else
                    {
                        dx = 0.0f;
                        dy = 1.0f;
                        dz = 0.0f;
                    }
                    const rglVec3 &o = world.o;
                    float t = (o.x - p0x) * dx + (o.y - p0y) * dy + (o.z - p0z) * dz;
                    float qx, qy, qz;
                    if (t < 0.0f)
                    {
                        qx = p0x;
                        qy = p0y;
                        qz = p0z;
                    }
                    else if (t > len)
                    {
                        qx = p1x;
                        qy = p1y;
                        qz = p1z;
                    }
                    else
                    {
                        qx = dx * t + p0x;
                        qy = dy * t + p0y;
                        qz = dz * t + p0z;
                    }
                    qx -= o.x;
                    qy -= o.y;
                    qz -= o.z;
                    if (sqrtf(qx * qx + qy * qy + qz * qz) < kind.missile_len * 0.01f)
                    {
                        armor_val += shield.body_armor() + 10;
                        if (no == cur_mission->player_agent_no)
                            rgl_window_manager.post_message_line(
                                language_manager.get_text(rglString("ui_hit_shield_on_back")), -1, false);
                    }
                }
            }
        }
    }

    float soak, reduction;
    int dt = blow.damage_type;
    if (dt == 0)
    {
        soak = module_ini_options.armor_soak_factor[0] * armor_val;
        reduction = armor_val * module_ini_options.armor_reduction_factor[0];
    }
    else if (dt == 1)
    {
        soak = module_ini_options.armor_soak_factor[1] * armor_val;
        reduction = armor_val * module_ini_options.armor_reduction_factor[1];
    }
    else if (dt == 2)
    {
        soak = module_ini_options.armor_soak_factor[2] * armor_val;
        reduction = armor_val * module_ini_options.armor_reduction_factor[2];
    }
    else
    {
        soak = 0.0f;
        reduction = 0.0f;
    }
    if (blow.item_kind >= 0 && (item_kinds[blow.item_kind].properties & (1ull << 44)))
    {
        soak *= module_ini_options.extra_penetration_factor_soak;
        reduction *= module_ini_options.extra_penetration_factor_reduction;
    }
    soak *= (float)(vc_rand() % 15817) / 15817.0f * 0.55f + 0.45f;
    raw = ((float)(vc_rand() % 15817) / 15817.0f * 0.1f + 0.9f) * raw;
    float excess = raw - soak;
    if (0.0f > excess)
        excess = 0.0f;
    float e = expf(reduction * 0.014f * ((float)(vc_rand() % 15817) / 15817.0f * 0.55f + 0.45f));
    float absorbed = 0.0f;
    if (!(reduction < 0.0001f))
        absorbed = (1.0f - 1.0f / e) * excess;
    absorbed += soak;
    float f = floorf(absorbed);
    int i = (int)f;
    int a;
    if (absorbed - f <= 0.5f)
        a = i;
    else
        a = i + 1;
    blow.absorbed = a;
    float dmg = raw - (float)a;
    blow.severity = dmg;
    if ((type == 1 && blow.bone == 7) || (type == 0 && blow.bone == 9))
    {
        dmg *= 1.2f;
        blow.severity = dmg;
        if (blow.item_kind >= 0)
        {
            unsigned char t = item_kinds[blow.item_kind].properties;
            if ((unsigned char)(t - 16) < 2 || (unsigned char)(t - 8) < 3)
                dmg *= 1.75f;
        }
    }
    else if (type == 0 && ((unsigned)(blow.bone - 1) < 2 || (unsigned)(blow.bone - 4) < 2))
        dmg *= 0.9f;
    if (0.0f > dmg)
        dmg = 0.0f;
    else
        dmg = dmg >= 500.0f ? 500.0f : dmg;
    blow.severity = dmg;
}
void Agent::register_blow(Blow &blow, const bool &flag)
{
    blow.damage = blow.damage < 1000.0f ? blow.damage : 1000.0f;
    if (flag)
        compute_blow_damage(blow);
    if (last_blow_valid != 0 && last_blow.severity > blow.severity)
        return;
    last_blow = blow;
    last_blow_valid = 1;
}
void Agent::add_stun(float duration)
{
    long long now = rgl_cur_msec[stun_timer_type];
    float t = -((float)(now - stun_msec) / 100000.0f);
    if (duration > t)
    {
        stun_msec = now - (long long)(int)(-duration * 100000.0f);
    }
    if ((unsigned)(basic_game.mode - 2) < 2)
    {
        if (player_no > 0)
        {
            MPL_event event;
            network_manager.get_add_stun_event(event, duration);
            multiplayer_data.players[player_no].add_event_to_send(event);
        }
    }
    if (no == cur_mission->player_agent_no && duration > 0.5f)
    {
        int voice = 7;
        bool flag = false;
        make_voice(flag, voice);
    }
}
// Starts the defend action for the current block direction (AI agents and
// auto-blocking players choose it; otherwise the one requested over the
// network) unless it is already current. An attack being released can only
// be cancelled early in its release (and not when field_1dc is set).
// WBRE_EQUIV _ZN5Agent18start_parry_actionEi: register allocation and block layout differ
void Agent::start_parry_action(int current)
{
    switch (action_slot[1].state)
    {
    case 201:
    case 206:
    case 211:
    case 216:
    case 221:
    case 226:
    case 231:
    case 236:
    case 241:
    case 246:
    case 251:
    case 256:
    case 261:
    case 266:
    case 271:
    case 276:
    case 281:
    case 286:
    case 291:
    case 296:
    case 301:
    case 306:
    case 479:
    case 485:
    case 490:
    {
        float limit = basic_game.mode == 1 ? 0.3f : 0.4f;
        if (action_slot[1].progress > limit || field_1dc != 0)
            return;
    }
    }
    int ready;
    int release;
    if (controller == 1 || ((agent_flags & 0x2000000000000ULL) &&
                            (basic_game.mode == 0 || network_manager.disallow_auto_block == 0)))
    {
        int flags = 0;
        flags = get_defend_movement_flag(flags) & 0x3e000;
        get_defend_action(flags, ready, release);
    }
    else
    {
        ready = next_parry_action;
        release = next_parry_release;
    }
    if (current != ready && ready != -1 && (action_slot[1].action_id & 0xfff) < 0x10)
    {
        parry_action = ready;
        field_90a0 = 1;
        field_90a4 = 0;
        agent_class = 0;
        parry_release = release;
        int channel = 1;
        int action = -15;
        set_action_channel(channel, action);
        action = 1;
        set_action_channel(action, parry_action);
    }
}
// Plays the parry recovery for the current defend action after blocking
// a blow, or a crushed-through stagger when the attack is much stronger
// than the defending weapon can take, and stuns the agent briefly.
// WBRE_EQUIV _ZN5Agent14register_parryERK4BlowRK10Attack_recRKiRKf: switch tables written as arithmetic; block layout differs
void Agent::register_parry(const Blow &blow, const Attack_rec &attack, const int &defend_kind, const float &)
{
    float d = (blow.damage_type == 2 ? 1.5f : 1.0f) * attack.speed;
    if (blow.item_kind >= 0)
    {
        const Item_kind &k = item_kinds[blow.item_kind];
        unsigned long long props = k.properties;
        int type = props & 0xff;
        if (type == 3)
            d *= 1.4f;
        else if (type == 4)
            d *= 1.3f;
        if (attack.dir == 3)
        {
            if (props & 0x20000000000000ull)
                d = 0.0f;
            else
                d += d;
        }
        else if (attack.dir == 0)
            d = 0.0f;
        d = d * ((k.weight + 1.0f) * 0.5f) * attack.speed;
    }
    float x = attack.hit_pos;
    float strength;
    if (0.5f > x)
    {
        x += 1.0f;
        goto band;
    }
    if (0.6f > x)
        strength = d * 1.5f;
    else if (1.1f > x)
    {
        x = (1.1f - x) * 0.6f + 1.2f;
        goto band;
    }
    else
        strength = d * 1.2f;
    goto weapon;
band:
    strength = 0.0f;
    if (!(1.0f > x))
    {
        if (!(x >= 2.0f))
        {
            if (!(1.2f > x))
                strength = d * x;
        }
        else
            strength = d + d;
    }
weapon:
    float resist;
    int w = get_weapon_item(1).item_id;
    if (w < 0)
        w = get_weapon_item(0).item_id;
    if (w < 0)
        resist = 1.0f;
    else
    {
        const Item_kind &k = item_kinds[w];
        int type = (unsigned char)k.properties;
        if (type == 7)
            resist = (k.weight * 0.3f + 1.0f + (float)k.missile_len * 0.01f * 0.7f) * 1.8f;
        else
        {
            float q = 100.0f / (float)k.speed_rating;
            resist = (k.weight + 1.0f) * 0.5f * q * q * 1.5f;
            if (type == 3)
                resist *= 1.3f;
            else if (type == 4)
                resist *= 1.5f;
        }
    }
    int a = parry_action;
    int base;
    if ((unsigned)(a - 0x136) < 2)
        base = 0x136;
    else if (a >= 0x13f && a <= 0x17c && (a - 0x13f) % 5 < 2)
        base = a - (a - 0x13f) % 5;
    else
        return;
    int stun;
    int action;
    if (attack.can_crush && defend_kind == 5 && strength / resist > 2.0f)
    {
        action = base + 4;
        stun = 2;
    }
    else
    {
        action = base + 2;
        if ((unsigned)(defend_kind - 5) > 1)
            return;
        stun = 0;
    }
    int channel = 1;
    set_action_channel(channel, action);
    add_stun((float)stun * 0.25f + 0.02f);
}

// WBRE_EQUIV _ZN7Mission22register_blow_to_agentERKiS1_R4Blow: identical control flow, calls and
// stores; only codegen differs (ours reloads the three network counters and lets GCC duplicate the
// attacker register_blow call sites instead of the target's shared tails, 751 vs 849 bytes)
// Records a blow landed on agent agent_no by the agent attacker_no: friends take
// it unconditionally (scaled by the number of clients when playing online), an
// enemy takes it as it comes, and a neutral only when cheering is on and it is
// a horse. Returns the severity the victim took (0 when the blow is dropped or, online, before the
// clients are told); Operation::run stores it.
float Mission::register_blow_to_agent(int const &attacker_no, int const &agent_no, Blow &blow)
{
    Agent &target = agents[(unsigned)agent_no];
    if (attacker_no >= 0)
    {
        Agent &attacker = agents[(unsigned)attacker_no];
        if (attacker.is_friend(target))
        {
            if (*(int *)((char *)&module_ini_options + 0x1a4) && attacker.controller == 1)
                return 0.0f;
            if (basic_game.mode == 0)
            {
                target.register_blow(blow, true);
                return blow.severity;
            }
            if (*(int *)((char *)&network_manager + 0x8) != 1)
                return 0.0f;
            if (cur_mission->blow_suppress)
                return 0.0f;
            target.compute_blow_damage(blow);
            float severity = blow.severity;
            float dealt = 0.0f;
            int clients = *(int *)((char *)&network_manager + 0xc);
            if (clients > 0)
            {
                if (clients <= 99)
                {
                    float scale = (float)clients * 0.01f;
                    if (scale < 0.0f)
                        scale = 0.0f;
                    else if (scale > 500.0f)
                        scale = 500.0f;
                    blow.severity = severity * scale;
                }
                target.register_blow(blow, false);
                dealt = blow.severity;
            }
            blow.severity = severity;
            int to_tell = *(int *)((char *)&network_manager + 0x10);
            if (to_tell <= 0)
                return dealt;
            void **missile_slot = (void **)((char *)&blow + 0x58);
            void *missile = *missile_slot;
            blow.bone = 0;
            if (missile)
            {
                if (*(int *)((char *)&network_manager + 0xc) == 0)
                    ((Missile *)missile)->stick_make_invisible();
                *missile_slot = 0;
            }
            if (to_tell <= 99)
            {
                float scale = (float)to_tell * 0.01f;
                if (scale < 0.0f)
                    scale = 0.0f;
                else if (scale > 500.0f)
                    scale = 500.0f;
                blow.severity *= scale;
            }
            if (target.type == 1)
            {
                int rider = attacker.horse_agent_no;
                if (rider >= 0 && rider < cur_mission->agents.num_allocated &&
                    cur_mission->agents[(unsigned)rider].valid)
                {
                    agents[(unsigned)rider].register_blow(blow,
                                                          false); // this mission's array, not cur_mission's
                    return dealt;
                }
                blow.severity *= 0.1f;
                attacker.register_blow(blow, false);
            }
            else
                attacker.register_blow(blow, false);
            return dealt;
        }
        if (!attacker.is_enemy(target))
        {
            if (!(mission_templates[mission_template_no].flags & 2) || target.type != 1)
                return 0.0f;
            target.register_blow(blow, true);
            return blow.severity;
        }
        target.register_blow(blow, true);
        return blow.severity;
    }
    target.register_blow(blow, true);
    return blow.severity;
}
