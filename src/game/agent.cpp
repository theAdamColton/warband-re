// Agent methods (see include/agent.h for the class layout).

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

// Inlined into the agent loops here as in mission.cpp; other files call the
// out-of-line copy.
template <class T> inline void rglStable_vector<T>::next(int &id)
{
    id++;
    while (id < num && !(*this)[id].valid)
        id++;
}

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

int Agent::get_currently_being_used_item_id() const
{
    return used_item_id;
}

// WBRE_EQUIV _ZN5Agent18set_action_channelERKiS1_: structure, call sequence and
// memory stores verified against the disassembly; remaining gap (2505 vs 2288
// bytes) is register allocation (this/ch assignment, param spill) and block
// layout
int Agent::set_action_channel(const int &hand, const int &channel)
{
    int ch = channel;
    int flags;
    int local_4c[3];
    bool b16;
    bool b17;
    bool local_4d;

    if (ch < 0)
    {
        if (actions_table->count < 0)
            return 0;
        flags = -ch;
        b16 = (ch != -1);
        ch = -1;
        b17 = false;
        if (action_slot[hand].channel == -1)
            b17 = (action_slot[hand].action_id_b == 0);
    }
    else
    {
        if (actions_table->count <= ch)
            return 0;
        flags = *(int *)(actions[ch].data + 0x144);
        b16 = true;
        b17 = false;
        if (action_slot[hand].channel == ch)
            b17 = (action_slot[hand].action_id_b == flags);
    }

    unsigned uVar14 = flags & 0xfff;
    if (uVar14 < (action_slot[hand].action_id & 0xfff))
    {
        if (action_slot[hand].state != -1 || action_slot[hand].channel != -1)
            return 0;
    }

    action_slot[hand].channel = ch;
    int uVar7;
    if (ch == -1)
    {
        action_slot[hand].action_id_b = 0;
        uVar7 = 0;
    }
    else
    {
        action_slot[hand].action_id_b = flags;
        uVar7 = flags;
    }
    bool b15 = module_ini_options.field_194 != 0;
    action_slot[hand].action_id = uVar7;
    if (b15)
    {
        if (basic_game.mode != 1 && agent_class == 5)
        {
            if (hand == 1 || (actions_table->base[ch].data[0xa5] & 4))
            {
                int s = action_slot[1].state;
                if ((unsigned)(s - 0x1d9) < 2 || s == 0xc4)
                {
                    if (wielded[0] >= 0 && (item_kinds[item_slot[wielded[0]].item_id].properties & 0xff) == 9)
                    {
                        if (s == 0x1d9)
                        {
                            if (action_slot[1].speed > 0.8f)
                                item_slot[wielded[0]].cur_ammo =
                                    (item_slot[wielded[0]].cur_ammo & 0xfffff0ff) | 0x200;
                            else if (action_slot[1].speed > 0.33f)
                                item_slot[wielded[0]].cur_ammo =
                                    (item_slot[wielded[0]].cur_ammo & 0xfffff0ff) | 0x100;
                        }
                        else if (s == 0x1da)
                        {
                            if (action_slot[1].speed > 0.7f)
                                item_slot[wielded[0]].cur_ammo =
                                    (item_slot[wielded[0]].cur_ammo & 0xfffff0ff) | 0x200;
                        }
                        else if (s == 0xc4 && action_slot[1].speed > 0.5f)
                        {
                            item_slot[wielded[0]].cur_ammo =
                                (item_slot[wielded[0]].cur_ammo & 0xfffff0ff) | 0x100;
                        }
                    }
                }
            }
        }
    }

    if (no == cur_mission->player_agent_no)
    {
        local_4c[2] = 0;
        if ((flags & 0x20000000) && basic_game.mode == 1)
            local_4c[2] = 1;
        cur_mission->add_new_player_animation_record(hand, channel, local_4c[2]);
    }

    b15 = true;
    if ((unsigned)(ch - 0xb8) <= 0xf)
        b15 = !((0x9003u >> (ch - 0xb8)) & 1);
    int cl = ((unsigned)(ch - 0x1d9) <= 2) || (ch == 0x1e3);

    float speed_s;
    int weapon;
    if (!(flags & 0x200000))
    {
        if (flags & 0x400000)
        {
            speed_s = get_weapon_speed(0, false);
            if (field_a10 == 0 && get_weapon_item(1).item_id >= 0)
            {
                weapon = 1;
                goto shared_speed;
            }
            goto shared_clamp;
        }
        action_slot[hand].speed = 1.0f;
        goto after_speed;
    }
    weapon = 0;
shared_speed:
    speed_s = get_weapon_speed(weapon, false);
shared_clamp:
    if (0.1f > speed_s)
        speed_s = 0.1f;
    else
        speed_s = 10.0f <= speed_s ? 10.0f : speed_s;
    action_slot[hand].speed = speed_s;
after_speed:
    if (b15 <= cl)
        action_slot[hand].speed *= field_91f8;

    const float pi = 3.1415927f;
    if (ch == 0x8d && horse_agent_no > -1)
    {
        void *group = cur_mission->agents.chunks[horse_agent_no >> 4];
        char *elem = (char *)group + (horse_agent_no & 0xf) * 0x94c0;
        float a = *(float *)(elem + 0x24);
        face_angle = a;
        if (a < -pi)
        {
            do
            {
                a += 2 * pi;
            } while (a < -pi);
            face_angle = a;
        }
        if (a > pi)
        {
            do
            {
                a -= 2 * pi;
            } while (a > pi);
            face_angle = a;
        }
        rglVec3 tv;
        float cosv;
        sincosf(a, &tv.x, &cosv);
        facing.z = 0.0f;
        facing.y = tv.x * 0.0f + cosv;
        facing.x = cosv * 0.0f - tv.x;
        face_heading = *(float *)(elem + 0x74);
    }

    if (!b17 && (unsigned)(basic_game.mode - 2) < 2)
    {
        local_4c[0] = channel;
        if (local_4c[0] < 0)
        {
            int t = (-local_4c[0] & 0xfff) * 2;
            if (flags & 0x20000000)
                t |= 1;
            local_4c[0] = -t;
        }
        if ((flags & 0x1000000) == 0 && b16)
        {
            local_4d = true;
            local_4c[1] = 0;
            local_4c[2] = 5 - (unsigned)(hand == 0);
            multiplayer_data.set_server_value(local_4c[1], no, local_4c[2], local_4c[0], local_4d);
        }
        else
        {
            local_4c[1] = 0;
            local_4c[2] = 5 - (unsigned)(hand == 0);
            multiplayer_data.edit_server_value_without_update(local_4c[1], no, local_4c[2], local_4c[0]);
        }
    }

    if ((flags & 0x8000000) != 0)
    {
        char *e = (char *)input->inner->elems + hand * 0xe0;
        *(int *)(e + 0x20) = 0;
        *(int *)(e + 0x24) = 0;
    }

    if (ch < 0 || hand != 0)
    {
        if (hand == 1 && get_weapon_item(0).item_id >= 0)
        {
            void *ent = entity_ptrs[wielded[0] + 9];
            if (ent != 0 || basic_game.mode != 1)
            {
                if (flags & 0x10000000)
                {
                    *(int *)((char *)ent + 0x108) = 0;
                    return 1;
                }
                *(int *)((char *)ent + 0x108) = 0xffff;
            }
        }
        return 1;
    }

    if (!(actions_table->base[ch].data[0xa5] & 4))
        return 1;
    if (action_slot[1].state == -1)
        return 1;
    int cur = action_slot[1].action_id & 0xfff;
    if (cur >= uVar14)
        return 1;
    if (action_slot[1].channel == -1 && action_slot[1].action_id_b == 0)
    {
        if (uVar14 < cur)
            return 1;
        action_slot[1].channel = -1;
        action_slot[1].action_id_b = 0;
        action_slot[1].action_id = 0;
        return 1;
    }
    if (uVar14 < cur)
        return 1;
    int mode = basic_game.mode;
    action_slot[1].channel = -1;
    action_slot[1].action_id_b = 0;
    action_slot[1].action_id = 0;
    if ((unsigned)(mode - 2) < 2)
    {
        local_4c[0] = -((uVar14 * 2) | ((flags & 0x20000000) ? 1 : 0));
        if ((flags & 0x1000000) == 0 && b16)
        {
            local_4d = true;
            local_4c[2] = 5;
            local_4c[1] = 0;
            multiplayer_data.set_server_value(local_4c[1], no, local_4c[2], local_4c[0], local_4d);
        }
        else
        {
            local_4c[2] = 5;
            local_4c[1] = 0;
            multiplayer_data.edit_server_value_without_update(local_4c[1], no, local_4c[2], local_4c[0]);
        }
    }
    return 1;
}

// Relation between the two agents' sides: a horse counts as its rider (a
// riderless horse, or one whose rider is dead, has no team). An agent may
// override the relation towards individual agents; otherwise the mission's
// team relation table decides.
bool Agent::is_enemy(const Agent &other) const
{
    int agent_no = no;
    int other_no = other.no;
    int my_team = team;
    if (type == 1)
    {
        my_team = -1;
        if (cur_mission->agents.is_valid(rider_agent_no) && cur_mission->agents[rider_agent_no].status == 1)
        {
            agent_no = rider_agent_no;
            my_team = cur_mission->agents[agent_no].team;
        }
    }

    int other_team;
    if (other.type == 1)
    {
        other_team = -1;
        if (cur_mission->agents.is_valid(other.rider_agent_no))
        {
            other_no = other.rider_agent_no;
            other_team = cur_mission->agents[other_no].team;
        }
    }
    else
        other_team = other.team;

    const Agent &agent = cur_mission->agents[agent_no];
    if (agent.has_relation_overrides)
        for (int i = 0; i < agent.relation_agents.size(); i++)
            if (agent.relation_agents[i] == other_no)
                return agent.relations[i] == -1;
    if ((unsigned int)my_team < 8 && (unsigned int)other_team < 8)
        return cur_mission->team_relations[my_team][other_team] == -1;
    return false;
}

// Same as is_enemy, testing for a friendly (1) relation.
bool Agent::is_friend(const Agent &other) const
{
    int agent_no = no;
    int other_no = other.no;
    int my_team = team;
    if (type == 1)
    {
        my_team = -1;
        if (cur_mission->agents.is_valid(rider_agent_no) && cur_mission->agents[rider_agent_no].status == 1)
        {
            agent_no = rider_agent_no;
            my_team = cur_mission->agents[agent_no].team;
        }
    }

    int other_team;
    if (other.type == 1)
    {
        other_team = -1;
        if (cur_mission->agents.is_valid(other.rider_agent_no))
        {
            other_no = other.rider_agent_no;
            other_team = cur_mission->agents[other_no].team;
        }
    }
    else
        other_team = other.team;

    const Agent &agent = cur_mission->agents[agent_no];
    if (agent.has_relation_overrides)
        for (int i = 0; i < agent.relation_agents.size(); i++)
            if (agent.relation_agents[i] == other_no)
                return agent.relations[i] == 1;
    if ((unsigned int)my_team < 8 && (unsigned int)other_team < 8)
        return cur_mission->team_relations[my_team][other_team] == 1;
    return false;
}

// Cap the couched-lance readiness at max.
void Agent::reduce_couched_lance_readiness(const float &max)
{
    if (max < couched_lance_readiness)
        couched_lance_readiness = max;
}

// Lance couching: readiness builds up while riding and drains while the lance
// is held couched (the rider's second action channel). AI agents, and single
// player on difficulty setting 0, only build it up at a fixed rate. Otherwise
// galloping (the horse's first action channel) first drops it to zero, and
// single player on setting 1 builds up twice as fast and drains at half speed.
void Agent::handle_couched_lance_readiness(const float &dt)
{
    if (controller == 1 || (basic_game.mode == 0 && rgl_config.lance_difficulty == 0))
    {
        couched_lance_readiness += dt * 0.15f;
        if (couched_lance_readiness < 0.0f)
            couched_lance_readiness = 0.0f;
        else if (couched_lance_readiness > 1.0f)
            couched_lance_readiness = 1.0f;
        if (couched_lance_readiness > 0.9f)
            couched_lance_ready = 1;
    }
    else
    {
        float factor = 1.0f;
        if (basic_game.mode == 0 && rgl_config.lance_difficulty == 1)
            factor = 2.0f;
        if (cur_mission->agents[horse_agent_no].action_slot[0].state == 0x230 ||
            cur_mission->agents[horse_agent_no].action_slot[0].state == 0x231)
            reduce_couched_lance_readiness(0.0f);
        int action = action_slot[1].state;
        if (action != 0x84 && action != 0x85)
            couched_lance_readiness += dt * 0.15f * factor;
        else if (couched_lance_readiness > 0.9f)
            couched_lance_readiness -= 0.11f / factor;
        else
            couched_lance_readiness -= dt * 0.23f / factor;
        if (couched_lance_readiness < 0.0f)
            couched_lance_readiness = 0.0f;
        else if (couched_lance_readiness > 1.0f)
            couched_lance_readiness = 1.0f;
    }
    if (basic_game.mode != 1 && couched_lance_readiness < 0.01f)
        couched_lance_ready = 0;
}

// Death animation for a killing blow from attacker_agent_no. Riders fall at
// random; on foot, a blow from behind, to the head, or to the body each have
// their own animations.
// WBRE_EQUIV _ZN5Agent19get_death_animationERKi: code matches; cold return blocks (0x1b1/0x1ae/0x1ac/dot) are laid out in a different order
int Agent::get_death_animation(const int &attacker_agent_no)
{
    if (horse_agent_no == -1)
    {
        rglVec3 attacker_pos;
        if (cur_mission->agents.is_valid(attacker_agent_no))
            attacker_pos = cur_mission->agents[attacker_agent_no].position;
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
            if (last_blow.bone == 9)
            {
                if (!last_blow.valid)
                {
                    if ((float)(vc_rand() % 15817) / 15817.0f < 0.7f)
                        return 0x1ac;
                    return 0x1af;
                }
                return 0x1ac;
            }
            if (last_blow.bone == 0 || last_blow.bone == 7)
                return 0x1ae;
            if (!last_blow.valid &&
                last_blow.dir.x * body_dir.x + last_blow.dir.y * body_dir.y + last_blow.dir.z * body_dir.z >
                    0.3f)
                return 0x1b0;
            return 0x1ad;
        }
        return 0x1b1;
    }
    switch (vc_rand() % 3)
    {
    case 1:
        return 0x1b3;
    case 2:
        return 0x1b4;
    default:
        return 0x1b2;
    }
}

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

// Attack-ready actions for the upper body.
bool Agent::is_attack_ready_up_action(const int &action) const
{
    switch (action)
    {
    case 0xeb:
    case 0x109:
    case 0x122:
    case 0x1de:
    case 0x1e4:
        return true;
    default:
        return false;
    }
}

bool Agent::is_attack_ready_action(const int &action) const
{
    switch (action)
    {
    case 200:
    case 205:
    case 210:
    case 215:
    case 220:
    case 225:
    case 230:
    case 235:
    case 240:
    case 245:
    case 250:
    case 255:
    case 260:
    case 265:
    case 270:
    case 275:
    case 280:
    case 285:
    case 290:
    case 295:
    case 300:
    case 305:
    case 478:
    case 484:
    case 489:
        return true;
    default:
        return false;
    }
}

// Attack-ready actions for the left swing.
bool Agent::is_attack_ready_left_action(const int &action) const
{
    switch (action)
    {
    case 205:
    case 225:
    case 260:
    case 275:
    case 285:
    case 300:
        return true;
    default:
        return false;
    }
}

// Attack-ready actions for the right swing.
bool Agent::is_attack_ready_right_action(const int &action) const
{
    switch (action)
    {
    case 200:
    case 220:
    case 255:
    case 270:
    case 280:
    case 305:
        return true;
    default:
        return false;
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

// Speed factor from encumbrance: 1 - 0.08 * weight / (strength + 10), at
// least 0; horses always move at full speed.
float Agent::move_speed() const
{
    if (type == 1)
        return 1.0f;
    float speed = 1.0f - equipment_weight * 0.08f / (float)(cur_game->troop_kinds[troop_no].strength + 10);
    if (speed < 0.0f)
        speed = 0.0f;
    return speed;
}

// Whether to extrapolate movement: always, except for the player's own horse
// once the last server update is older than the prediction window.
bool Agent::do_predict_movement() const
{
    if (type == 1 && rider_agent_no == cur_mission->player_agent_no)
        return (long long)rgl_cur_msec[2] - multiplayer_data.last_server_update_msec <=
               multiplayer_data.predict_movement_window;
    return true;
}

// Whether the camera may follow this agent: a human with input; in
// multiplayer a dead one only for a short time after death.
bool Agent::camera_attachable()
{
    if (type != 0 || input == 0)
        return false;
    if (basic_game.mode == 0 || status == 1)
        return true;
    return (float)(long)(rgl_cur_msec[death_timer_type] - death_msec) / 100000.0f <
           network_manager.dead_camera_time;
}

// Request sprinting for a human on foot with energy left that is not in an
// upper-body action or one of lower-body actions 3..6; a new sprint starts
// after a 2 s delay.
void Agent::check_for_sprinting()
{
    if (type == 0 && sprint_energy > 0 && horse_agent_no < 0 && action_slot[1].state == -1 &&
        (action_slot[0].state < 3 || action_slot[0].state > 6) && !(agent_flags & 0x10000000000ULL))
    {
        sprint_requested = true;
        if (!sprinting)
            sprint_start_msec = rgl_cur_msec[sprint_timer_type] + 200000;
    }
}

// Switch to ai_state 12 (cheering) when the template allows it, the battle has
// started, and some hostile team has a positive count in team_counts.
void Agent::check_cheer()
{
    if ((mission_templates[cur_mission->mission_template_no].flags & 2) && cur_mission->battle_started)
    {
        for (int i = 0; i < 8; i++)
        {
            if (cur_mission->team_relations[team][i] == -1 &&
                (cur_mission->team_counts[i].count_1 > 0 || cur_mission->team_counts[i].count_0 > 0))
            {
                ai_state = 12;
                ai_substate = 0;
                return;
            }
        }
    }
}

// Play the agent's skin-specific sound for the given voice type, if any.
void Agent::make_voice(const bool &flag, const int &voice)
{
    if (skin_no < face_gen.num_skins)
    {
        int sound = face_gen.skins[skin_no].voices[voice];
        if (sound >= 0)
            make_voice_sound(flag, sound, false);
    }
}

// Enemies (other than horses) going after this agent; one on foot counts
// once, a mounted one twice.
int Agent::get_number_of_enemies_following()
{
    int count = 0;
    rglStable_vector<Agent> &agents = cur_mission->agents;
    for (int i = agents.first(); i < agents.num; agents.next(i))
    {
        Agent &agent = agents[i];
        if (agent.type == 1)
            continue;
        if (!is_enemy(agent))
            continue;
        int add = agent.horse_agent_no < 0 ? 1 : 2;
        if (agent.follow_agent_no == no)
            count += add;
    }
    return count;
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

// Parried reaction actions. GCC folds the comparisons into three bit tests
// and the value 128 test; the order of the comparisons is what reproduces the
// target's placement of those tests.
int Agent::is_attack_parried_action(const int &action) const
{
    return action == 128 || action == 229 || action == 234 || action == 239 || action == 244 ||
           action == 259 || action == 264 || action == 274 || action == 279 || action == 294 ||
           action == 299 || action == 477 || action == 224 || action == 254 || action == 269 ||
           action == 284 || action == 309 || action == 481 || action == 487 || action == 492 ||
           action == 289 || action == 304;
}

// Blocked reaction actions, listed like is_attack_parried_action (each one
// below the matching parried action).
int Agent::is_attack_blocked_action(const int &action) const
{
    return action == 128 || action == 228 || action == 233 || action == 238 || action == 243 ||
           action == 258 || action == 263 || action == 273 || action == 278 || action == 293 ||
           action == 298 || action == 477 || action == 223 || action == 253 || action == 268 ||
           action == 283 || action == 308 || action == 482 || action == 488 || action == 493 ||
           action == 288 || action == 303;
}

// Class a troop agent belongs to by default: 0 for no troop, 2 when mounted
// (riding a horse), otherwise 1 if the troop has flag bit 26 set.
int Agent::get_default_class() const
{
    if (troop_no < 0)
        return 0;
    if (horse_agent_no >= 0)
        return 2;
    return (cur_game->troop_kinds[troop_no].flags >> 26) & 1;
}

// WBRE_EQUIV _ZN5Agent19clear_special_classEv: team address should be ((team + 0x537) << 5) + 0x10 (as in Mission::get_hold_fire_order_from_group_class), not folded into one displacement
// Drop the agent's special class, taking it out of its group's count. The
// team index is clamped to 7 (single player) or 250 (multiplayer).
void Agent::clear_special_class()
{
    if (special_class >= 0)
    {
        long t = group_no_client;
        if (!basic_game.mode)
        {
            if ((unsigned)group_no_client > 7)
                t = 7;
        }
        else if ((unsigned)group_no_client > 250)
            t = 250;
        cur_mission->teams[t].groups[special_class].num_special--;
    }
    special_class = -1;
}

// WBRE_EQUIV _ZN5Agent20is_updated_by_serverERKi: the two return-true paths are not merged
// Whether the server owns this agent's state in the given network mode.
bool Agent::is_updated_by_server(const int &mode)
{
    if ((mode == 0 && horse_agent_no > 0) || mode == 2)
        return type == 1;
    return true;
}

// WBRE_EQUIV _ZN5Agent18integrate_velocityERKf: load/store scheduling of the vector add differs
// Applies the velocity to the position unless a pending integrate is due.
void Agent::integrate_velocity(const float &dt)
{
    if ((integrate_flag & 1) &&
        (float)(long long)(rgl_cur_msec[integrate_timer_type] - integrate_msec) / 100000.0f >= 0.0f)
        return;
    pos_vel = pos_vel + vel;
}

// WBRE_EQUIV _ZN5Agent17set_special_classERKi: cur_mission->teams load is hoisted out of the branch
// Moves the agent to a special group (counted per team), restarting the
// class-change timer.
void Agent::set_special_class(const int &cls)
{
    long t = group_no_client;
    if (!basic_game.mode)
    {
        if ((unsigned)group_no_client > 7)
            t = 7;
    }
    else if ((unsigned)group_no_client > 250)
        t = 250;
    if (special_class >= 0)
        cur_mission->teams[t].groups[special_class].num_special--;
    special_class = cls;
    cur_mission->teams[t].groups[cls].num_special++;
    class_change_msec = rgl_cur_msec[timer_type] + 1500000;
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

// WBRE_EQUIV _ZNK5Agent11is_chargingEv: state lands in edx (target eax) so the false return's xor is hoisted above the 476 test, 107 vs 106 bytes
// Charging: both action channels in the couched lance pose (132/133) or the
// charge pose (476), with the hand-1 channel blend above 0.1.
bool Agent::is_charging() const
{
    int state = action_slot[1].state;
    if (((state == 132 || state == 133) &&
         (action_slot[1].channel == 132 || action_slot[1].channel == 133)) ||
        (state == 476 && action_slot[1].channel == 476))
        return *(float *)((char *)input->inner->elems + 0xe0) > 0.1f;
    return false;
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

// WBRE_EQUIV _ZNK5Agent21get_ideal_speed_humanEv: register allocation and block layout differ (sprint/AI factor blocks merged differently)
// Desired walking velocity (x: sideways, y: forward) for a human agent:
// the straight-line input velocity scaled by sprinting, charging AI, water
// depth, ground slope and vertical motion, capped by encumbrance and the
// athletics skill, and limited to 2.25 when the agent may not sprint (flag 40).
rglVec2 Agent::get_ideal_speed_human() const
{
    float sprint = 1.0f;
    if (sprint_requested)
    {
        float t = (float)(long)(rgl_cur_msec[sprint_timer_type] - sprint_start_msec) / 100000.0f;
        if (t > 0.0f)
        {
            t *= 0.2f;
            if (t < 0.2f)
                sprint = t + 1.0f;
            else
                sprint = 1.2f;
        }
    }
    float ai = ai_state == 15 ? 1.1f : 1.0f;
    float water;
    float level = cur_mission->water_level;
    if (level > position.z)
    {
        water = 1.0f - (level - position.z) * 0.5f;
        if (water < 0.4f)
            water = 0.4f;
    }
    else
        water = cur_mission->weather_mode == 1 ? 0.9f : 1.0f;
    float limit = water * ai * sprint * speed_multiplier;

    rglVec2 v;
    get_straight_velocity(v);
    v.y = v.y * ai * sprint * speed_multiplier;
    v.x = v.x * ai * sprint * speed_multiplier;
    int state = action_slot[1].state;
    if (state == 0xb2 && action_slot[1].progress > 0.5f)
        v.y *= 0.8f;
    else
    {
        int id = get_weapon_item(0).item_id;
        if (id >= 0 && v.y < 0.0f)
        {
            int type = (unsigned char)item_kinds[id].properties;
            if (type == 16 || type == 17 || (type >= 8 && type <= 10))
            {
                switch (state)
                {
                case 0xb2:
                case 0xb6:
                case 0xba:
                case 0xbb:
                case 0xbc:
                case 0xbd:
                case 0xbe:
                case 0xc1:
                case 0xc2:
                case 0xc3:
                case 0xc4:
                case 0xc5:
                case 0x1d7:
                    v.y *= 0.6f;
                    break;
                }
            }
        }
    }

    // Walking direction in the world, then its slope along the ground.
    const rglQuad *quad = ground_quad;
    float dx = v.x, dy = v.y, dz = 0.0f;
    float len = sqrtf(dy * dy + dx * dx + dz * dz);
    if (len > 1e-10f)
    {
        float inv = 1.0f / len;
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
    float wx = body_dir.x * dx + body_fwd.x * dy + body_up.x * dz;
    float wy = body_dir.y * dx + body_fwd.y * dy + body_up.y * dz;
    float wz = body_dir.z * dx + body_fwd.z * dy + body_up.z * dz;
    const rglVec3 &n = quad->vertices[4];
    float cx = wy * n.z - wz * n.y;
    float cy = wz * n.x - wx * n.z;
    float cz = wx * n.y - wy * n.x;
    float ex = n.y * cz - n.z * cy;
    float ey = n.z * cx - n.x * cz;
    float ez = n.x * cy - n.y * cx;
    float factor = 1.0f;
    len = sqrtf(ey * ey + ex * ex + ez * ez);
    if (len > 1e-10f)
    {
        float slope = ez * (1.0f / len);
        if (slope > 0.01f)
        {
            factor = 1.0f - slope * 0.8f;
            float nz = quad->vertices[4].z;
            if (nz < 0.6f)
            {
                int flags = ground_quad->flags;
                if (flags & 0x10)
                {
                    float t = nz - 0.3f;
                    factor *= t < 0.0f ? 0.0f : t * 3.3333333f;
                }
                else if (flags & 0x80000)
                {
                    float t = nz - 0.3f;
                    factor *= t < 0.0f ? 0.05f : t * 3.3333333f + 0.05f;
                }
            }
        }
        else if (slope < -0.3f)
        {
            factor = slope * 0.5f + 1.0f;
            float nz = quad->vertices[4].z;
            if (nz < 0.7f && (ground_quad->flags & 0x80010))
            {
                float t = nz - 0.2f;
                factor *= t < 0.0f ? 0.05f : t + t + 0.05f;
            }
        }
    }
    float vz = position_delta.z;
    if (vz > 0.0001f)
        factor *= 1.0f - vz * 0.2f;
    else if (vz < -0.0001f)
    {
        float k = vz * 0.5f + 0.7f;
        factor *= k < 0.0f ? 0.0f : k;
    }

    float speed = ai * factor * sprint * speed_multiplier;
    if (v.y < -0.1f)
    {
        speed *= 0.9f;
        limit *= 0.9f;
    }
    len = sqrtf(v.y * v.y + v.x * v.x);
    if (len > 0.0f)
    {
        float inv = 1.0f / len;
        v.x *= inv;
        v.y *= inv;
    }
    limit = limit < len ? limit : len;
    speed = speed < limit ? speed : limit;

    // Encumbrance (a ranged weapon in hand counts extra) against athletics
    // and agility.
    float weight = equipment_weight;
    int id = get_weapon_item(0).item_id;
    if (id >= 0)
        weight += item_kinds[id].missile_len * 0.01f * (item_kinds[id].weight * 2.5f);
    const Troop_kind &troop = cur_game->troop_kinds[troop_no];
    int athletics = troop.get_skill_level(25);
    if (athletics > skills[25].max_level)
        athletics = skills[25].max_level;
    float ability, carry;
    if (module_ini_options.field_190)
    {
        ability = athletics * 6.0f + 25.0f + troop.agility;
        carry = 30.0f;
    }
    else
    {
        ability = troop.agility * 0.7f + (athletics * 3.0f + 25.0f);
        carry = 70.0f;
    }
    float mobility = (ability * (carry / (weight + carry)) + 90.0f) / 100.0f;

    rglVec2 r;
    r.y = v.y * speed * 2.5f * mobility;
    r.x = speed * v.x * 2.5f * mobility * 0.95f;
    if (agent_flags & (1ull << 40))
    {
        float sq = r.y * r.y + r.x * r.x;
        if (sq > 5.0625f)
        {
            float k = 2.25f / sqrtf(sq);
            r.x *= k;
            r.y *= k;
        }
    }
    return r;
}

float get_move_look_angle_dif(const rglVec2 &move, const rglVec2 &look);

// WBRE_EQUIV _ZN5Agent21compute_body_rotationEf: branch layout of the target-angle clamp and the turn-rate selection differ
// Turn the upper body towards the look direction: the target is the angle
// between movement and look, clamped to [body_rotation_min,
// body_rotation_max] (to the nearer bound when outside). On horseback, aiming
// low with a weapon keeps the body out of a window around the horse's rider
// offset. The rotation then eases towards the target at a rate set by the
// current upper-body action and the weapon in hand, and is wrapped to [-pi, pi].
void Agent::compute_body_rotation(float dt)
{
    rglVec2 move, look;
    float a = look_yaw_extra + look_yaw;
    float s = sinf(a), c = cosf(a);
    look.x = 0.0f * c - s;
    look.y = c + s * 0.0f;
    a = face_heading + face_angle;
    s = sinf(a);
    c = cosf(a);
    move.x = 0.0f * c - s;
    move.y = c + s * 0.0f;
    float target = get_move_look_angle_dif(move, look);

    float r;
    bool inside;
    if (target >= body_rotation_min && target < body_rotation_max)
    {
        r = target;
        inside = true;
    }
    else
    {
        float d_min = fabsf(body_rotation_min - target);
        if (d_min > 3.1415927f)
            d_min = 6.2831855f - d_min;
        float d_max = fabsf(body_rotation_max - target);
        if (d_max > 3.1415927f)
            d_max = 6.2831855f - d_max;
        r = d_min < d_max ? body_rotation_min : body_rotation_max;
        inside = false;
    }

    int state = action_slot[1].state;
    int aim;
    if (state == 0x109 || state == 0x10a)
        aim = 3;
    else if (state == 0x113 || state == 0x114 || state == 0x11d || state == 0x11e)
        aim = 2;
    else if (state == 0x10e || state == 0x10f || state == 0x118 || state == 0x119)
        aim = 1;
    else if (state == 0xf0 || state == 0xf1 || state == 0xf5 || state == 0xf6 || state == 0xfa ||
             state == 0xfb || state == 0x84 || state == 0x85)
        aim = 0;
    else
        aim = -1;

    if (cur_mission->agents.is_valid(horse_agent_no) && aim != -1)
    {
        float up, down, pitch_limit;
        if (aim == 2)
        {
            up = 1.5f;
            down = -1.16f;
            pitch_limit = -0.1f;
        }
        else if (aim == 1)
        {
            up = 1.0f;
            down = -1.1f;
            pitch_limit = -0.1f;
        }
        else if (aim == 3)
        {
            up = 0.8f;
            down = -0.2f;
            pitch_limit = 10.0f;
        }
        else if (aim == 0)
        {
            up = 0.6f;
            down = -0.0f;
            pitch_limit = -0.1f;
        }
        else
        {
            up = 0.3f;
            down = -0.5f;
            pitch_limit = -0.1f;
        }
        if (asinf(look_pitch + look_dir.z) < pitch_limit)
        {
            float centre = cur_mission->agents[horse_agent_no].rider_yaw_offset;
            float lo = down + centre;
            float hi = centre + up;
            if (r > lo && r < hi)
            {
                r = r > 0.0f ? hi : lo;
                body_rotation_active = true;
                goto turn;
            }
        }
    }
    if ((unsigned)(action_slot[1].state - 0x84) < 2 || !inside)
        body_rotation_active = true;
    else if (!body_rotation_active)
    {
        body_rotation = r;
        goto wrap;
    }

turn:
    {
        state = action_slot[1].state;
        const Item *item = 0;
        int slot = wielded[0];
        if (slot >= 0 && item_slot[slot].item_id >= 0)
            item = &item_slot[slot];
        float rate, max_step;
        if (state == 0x10f || state == 0x114 || state == 0x119 || state == 0x11e)
        {
            rate = 0.0f;
            max_step = 0.0f;
        }
        else if (state == 0xf1 || state == 0xf6 || state == 0xfb || state == 0x10a)
        {
            rate = 8.0f;
            max_step = 2.0f;
        }
        else if (state == 0x84 || state == 0x85)
        {
            rate = 6.4f;
            max_step = 1.6f;
        }
        else
        {
            int type = -1;
            if (item && item->item_id >= 0)
                type = (unsigned char)item_kinds[item->item_id].properties;
            if ((type >= 8 && type <= 10) || type == 16 || type == 17)
            {
                rate = 12.8f;
                max_step = 3.2f;
            }
            else
            {
                rate = 19.2f;
                max_step = 4.8f;
            }
        }
        float k = rate * dt;
        if (k > 1.0f)
            k = 1.0f;
        max_step *= dt;
        float step = (r - body_rotation) * k;
        if (step < -max_step)
            step = -max_step;
        else if (step >= max_step)
            step = max_step;
        body_rotation += step;
        if (fabsf(target - body_rotation) < 0.01f)
            body_rotation_active = false;
    }

wrap:
    while (body_rotation > 3.1415927f)
        body_rotation -= 6.2831855f;
    while (body_rotation < -3.1415927f)
        body_rotation += 6.2831855f;
}

// Allowed body rotation range (min, max) of a rider for each riding stance
// (bits 12-15 of the upper-body action id).
struct Ride_rotation_limits
{
    float min;
    float max;
};
static const Ride_rotation_limits ride_rotation_limits[12] = {
    {0.0f, 0.0f},  {-0.5f, 3.14159265f}, {-1.3f, 2.8f}, {-1.5f, 2.5f},   {-3.0f, 1.0f}, {-2.0f, 2.0f},
    {-1.5f, 2.4f}, {-2.0f, 2.0f},        {-2.0f, 2.0f}, {-0.65f, 0.75f}, {-1.3f, 3.0f}, {-2.0f, 2.0f},
};

// WBRE_WIP _ZN5Agent30handle_body_rotation_horsebackERKf: the target folds only the min limit into the not-riding branch and loads the max after the min store (we load both up front); equiv also differs on stance ids 12-15, which read past the table into the next .rodata
// Eases the rider's body rotation range towards the limits of the current
// riding stance, then turns the body within it.
void Agent::handle_body_rotation_horseback(const float &dt)
{
    ride_rotation_kind = 0;
    if (action_slot[1].state >= 0 && horse_agent_no >= 0)
        ride_rotation_kind = ((unsigned int)action_slot[1].action_id & 0xf000) >> 12;
    body_rotation_min += (ride_rotation_limits[ride_rotation_kind].min - body_rotation_min) * 2.0f * dt;
    body_rotation_max += (ride_rotation_limits[ride_rotation_kind].max - body_rotation_max) * 2.0f * dt;
    compute_body_rotation(dt);
}

// The live non-horse, non-friendly agent we are most likely engaging: rated
// by how directly we look at it (2D, plus 0.5, capped at 1.2) times its
// closeness 1/(dist + 0.5) (capped at 1); -1 if none rates above 0.07.
// WBRE_EQUIV _ZNK5Agent19get_immediate_enemyEv: register allocation and loop layout differ
int Agent::get_immediate_enemy() const
{
    int best = -1;
    float best_rating = 0.07f;
    Mission *m = cur_mission;
    int i = 0;
    while (i < m->agents.num && !m->agents[i].valid)
        i++;
    if (i >= m->agents.num)
        return -1;
    for (; i < cur_mission->agents.num;)
    {
        const Agent &other = cur_mission->agents[i];
        if (i != no && other.status == 1 && other.type != 1 && !is_friend(other))
        {
            rglVec3 d = other.position - position;
            float dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
            if (dist > 1e-10f)
            {
                d.x *= 1.0f / dist;
                d.y *= 1.0f / dist;
            }
            else
            {
                d.x = 0.0f;
                d.y = 1.0f;
            }
            float facing = d.x * look_dir.x + d.y * look_dir.y + 0.5f;
            facing = facing < 0.0f ? 0.0f : (facing > 1.2f ? 1.2f : facing);
            float closeness = 1.0f / (dist + 0.5f);
            closeness = closeness < 0.0f ? 0.0f : (closeness > 1.0f ? 1.0f : closeness);
            if (facing * closeness > best_rating)
            {
                best_rating = facing * closeness;
                best = i;
            }
        }
        i++;
        while (i < cur_mission->agents.num && !cur_mission->agents[i].valid)
            i++;
    }
    return best;
}

// The live enemy most likely to be attacking us: of the enemies in a melee
// attack action, the one rating highest by how directly we face it (+0.8),
// closeness 1/(dist + 0.5) and how directly it faces us (0.5 - dot), each
// clamped to [0, 1]; -1 if none.
// WBRE_EQUIV _ZNK5Agent18get_attacker_agentEv: register allocation and loop layout differ
int Agent::get_attacker_agent() const
{
    int best = -1;
    float best_rating = 0.0f;
    for (int i = cur_mission->agents.first(); i < cur_mission->agents.num; cur_mission->agents.next(i))
    {
        const Agent &other = cur_mission->agents[i];
        int action = other.action_slot[1].state;
        if (action < 0 || !is_enemy(other) || other.status != 1)
            continue;
        int which, kind;
        get_attack_action_info(action, which, kind);
        if (which == -1)
            continue;
        rglVec3 d = other.position - position;
        float dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
        if (dist > 1e-10f)
        {
            float inv = 1.0f / dist;
            d.x *= inv;
            d.y *= inv;
            d.z *= inv;
        }
        else
        {
            d.x = 0.0f;
            d.y = 1.0f;
            d.z = 0.0f;
        }
        float facing = look_dir.x * d.x + look_dir.y * d.y + look_dir.z * d.z + 0.8f;
        facing = facing < 0.0f ? 0.0f : (facing > 1.0f ? 1.0f : facing);
        float closeness = 1.0f / (dist + 0.5f);
        closeness = closeness < 0.0f ? 0.0f : (closeness > 1.0f ? 1.0f : closeness);
        float facing_us = 0.5f - (d.x * other.look_dir.x + d.y * other.look_dir.y + d.z * other.look_dir.z);
        facing_us = facing_us < 0.0f ? 0.0f : (facing_us > 1.0f ? 1.0f : facing_us);
        float rating = facing_us * (facing * closeness);
        if (rating > best_rating)
        {
            best = i;
            best_rating = rating;
        }
    }
    return best;
}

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

// Block direction flag (0x2000 up, 0x4000 left, 0x8000 down, 0x10000 none
// or right) for the given block control mode: automatic (0) blocks against
// the current attacker's swing, mouse modes (1-2) use this frame's mouse
// movement, key mode (3) the last direction key pressed. Multiplayer servers
// may disallow automatic blocking, which then falls back to the mouse.
// WBRE_EQUIV _ZNK5Agent24get_defend_movement_flagERKi: get_attack_action_info is inlined here but called (with a stack guard) in the target; branch layout differs
int Agent::get_defend_movement_flag(const int &block_mode) const
{
    if (block_mode == 0)
    {
        if (basic_game.mode == 0 || network_manager.disallow_auto_block == 0)
        {
            int attacker = get_attacker_agent();
            if (attacker != -1)
            {
                const Agent &other = cur_mission->agents[attacker];
                int which = 0;
                int kind = 0;
                if (other.action_slot[1].state >= 0)
                {
                    get_attack_action_info(other.action_slot[1].state, which, kind);
                    if ((unsigned)which < 2)
                    {
                        if (kind == 2)
                            return 0x2000;
                        if (kind == 1)
                            return 0x4000;
                        if (kind == 3)
                            return 0x8000;
                    }
                }
            }
            return 0x10000;
        }
    }
    else if (block_mode >= 2)
    {
        switch (cur_mission->last_key_press)
        {
        case 0:
            return 0x8000;
        case 2:
            return 0x4000;
        case 3:
            return 0x2000;
        }
        return 0x10000;
    }
    float dy = rgl_keys.mouse_dy * rgl_config.mouse_sensitivity;
    if (rgl_config.invert_mouse_y)
        dy = -dy;
    if (dy < rgl_keys.mouse_dx)
    {
        if (-dy < rgl_keys.mouse_dx)
            return 0x2000;
        return 0x8000;
    }
    if (rgl_keys.mouse_dx < -dy)
        return 0x4000;
    return 0x10000;
}

// Attack direction (0 thrust, 1 right, 2 left, 3 overhead) for an attack
// with the item in hand. Mounted agents swing to the side they are looking
// at; otherwise two random candidates are drawn, weighted by the damage of
// each valid direction when the module asks for it. The player picks with
// player_attack_dir. If the primary choice is not valid for the weapon, the
// secondary is retried with random redraws, then the first valid one taken.
// Weapons with fixed attack capabilities (the 0xff000 bits) return 0.
// WBRE_EQUIV _ZNK5Agent14get_attack_dirEi: register allocation and block layout differ
int Agent::get_attack_dir(int hand) const
{
    unsigned fixed = 0;
    Item item = get_weapon_item(hand);
    if (item.item_id != -1)
        fixed = item_kinds[item.item_id].capabilities & 0xff000;
    int primary;
    int secondary;
    if (horse_agent_no < 0)
    {
        if (!module_ini_options.ai_decide_direction_according_to_damage)
        {
            primary = vc_rand() & 3;
            secondary = vc_rand() & 3;
        }
        else
        {
            int swing = item.strike_damage(0);
            if (swing > 0)
            {
                swing = (int)((float)swing * 0.75f);
                if (swing < 1)
                    swing = 1;
            }
            int thrust = item.strike_damage(1);
            int weights[4] = {0, 0, 0, 0};
            if (check_attack_dir_validity(hand, 0))
                weights[0] = thrust;
            if (check_attack_dir_validity(hand, 1))
                weights[1] = swing;
            if (check_attack_dir_validity(hand, 2))
                weights[2] = swing;
            if (check_attack_dir_validity(hand, 3))
            {
                if (item.item_id >= 0 && (item_kinds[item.item_id].properties & 0x20000000000000ULL))
                    weights[3] = thrust;
                else
                    weights[3] = swing;
            }
            int total = weights[0] + weights[1] + weights[2] + weights[3];
            int r1 = 0;
            int r2 = 0;
            if (total >= 2)
            {
                r1 = vc_rand() % total;
                r2 = vc_rand() % total;
            }
            primary = r1;
            for (int i = 0; i < 4; i++)
            {
                primary -= weights[i];
                if (primary < 0)
                {
                    primary = i;
                    break;
                }
            }
            secondary = r2;
            for (int i = 0; i < 4; i++)
            {
                secondary -= weights[i];
                if (secondary < 0)
                {
                    secondary = i;
                    break;
                }
            }
        }
        if (primary == secondary)
            secondary = 3 - primary;
    }
    else
    {
        rglVec2 look;
        look.x = look_dir.x;
        look.y = look_dir.y;
        secondary = 0;
        primary = get_move_look_angle_dif(*(const rglVec2 *)&facing, look) < 0.0f ? 1 : 2;
    }
    if (no == cur_mission->player_agent_no)
    {
        int enemy = get_immediate_enemy();
        if (rgl_config.control_attack_direction != 0 || enemy != -1)
            primary = player_attack_dir(enemy);
    }
    if (fixed)
        return 0;
    if (check_attack_dir_validity(hand, primary))
        return primary;
    for (int tries = 10; tries != 0; tries--)
    {
        if (check_attack_dir_validity(hand, secondary))
            return secondary;
        secondary = vc_rand() & 3;
    }
    for (int dir = 0; dir < 4; dir++)
        if (check_attack_dir_validity(hand, dir))
            return dir;
    return primary;
}

// Picks the agent to fight in melee from the nearby-agent cache: closer is
// better (less so on horseback), ranged-weapon wielders get 1.5x, riders
// 0.85x, and agents already busy with attackers are less attractive, with
// up to 20% random variation. AI agents in state 15 are strongly penalised.
// Without any cached candidate the nearest live human enemy is returned.
// WBRE_WIP _ZN5Agent19select_melee_targetEv: register allocation and loop layout differ [demoted seed=0x85f731933e001486: run #60 (mvec:0x40f5b40): stop mismatch: target=fault:0x8 vs ours=pages]
int Agent::select_melee_target()
{
    int selected = -1;
    float best = -100.0f;
    for (int i = 0; i < num_ai_cache; i++)
    {
        int agent_no = ai_cache[i].agent_no;
        const Agent &other = cur_mission->agents[agent_no];
        if (other.status != 1)
            continue;
        rglVec3 d = other.position - position;
        float dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
        float rating;
        if (horse_agent_no < 0)
        {
            rating = 100.0f / (dist + 0.5f);
            rating = rating < 100.0f ? rating : 100.0f;
        }
        else
        {
            rating = 100.0 / (dist + 20.0);
            rating = rating < 100.0f ? rating : 100.0f;
        }
        Item weapon = cur_mission->agents[ai_cache[i].agent_no].get_weapon_item(0);
        if (weapon.item_id >= 0)
        {
            int kind = item_kinds[weapon.item_id].properties & 0xff;
            if ((unsigned)(kind - 8) < 3 || (unsigned)(kind - 16) < 2)
                rating *= 1.5f;
        }
        const Agent &target = cur_mission->agents[ai_cache[i].agent_no];
        if (target.horse_agent_no != -1)
            rating *= 0.85f;
        if (target.controller == 1 && target.ai_state == 15)
        {
            int n = target.num_attackers + 1;
            rating *= 1.0f / ((float)(n * n) + 4.0f);
            if (horse_agent_no == -1 || target.horse_agent_no != -1)
                rating *= 0.05f;
        }
        else
            rating *= 1.0f / ((float)target.num_attackers + 4.0f);
        rating *= (float)(vc_rand() % 15817) / 15817.0f * 0.2f + 1.0f;
        if (!(rating > best))
            continue;
        best = rating;
        selected = ai_cache[i].agent_no;
    }
    if (selected >= 0)
        return selected;
    float best_dist2 = 1e9f;
    for (int i = cur_mission->agents.first(); i < cur_mission->agents.num; cur_mission->agents.next(i))
    {
        Agent &other = cur_mission->agents[i];
        if (other.status != 1 || other.type != 0 || i == no || !is_enemy(other))
            continue;
        rglVec3 d = other.position - position;
        float dist2 = d.x * d.x + d.y * d.y + d.z * d.z;
        if (dist2 < best_dist2)
        {
            best_dist2 = dist2;
            selected = i;
        }
    }
    return selected;
}

// Hand mode for the walk/stand animations, from the item in hand 0: 0 if
// none; 2 for item type 4 with hand 1 empty; for types 9 and 17, 1 if
// capabilities bits 36..38 are set, else 2; for types 2..4, 3 if property
// 0x200000 is set, else 1; 1 otherwise.
// WBRE_EQUIV _ZNK5Agent13get_hand_modeEv: target keeps item in r9 (callee get_weapon_item is WIP) and lays the left == -1 test out of line
int Agent::get_hand_mode() const
{
    int right = get_weapon_item(0).item_id;
    int left = get_weapon_item(1).item_id;
    if (right < 0)
        return 0;
    const Item_kind &kind = item_kinds[right];
    int type = kind.properties & 0xff;
    if (left == -1 && type == 4)
        return 2;
    if (type == 9)
        return (kind.capabilities & 0x7000000000ULL) ? 1 : 2;
    if (type == 17)
        return (kind.capabilities & 0x7000000000ULL) ? 1 : 2;
    if (type >= 2 && type <= 4)
        return (kind.properties & 0x200000) ? 3 : 1;
    return 1;
}

// Melee ready/release actions for an attack in direction dir (0 thrust,
// 1 right, 2 left, 3 overhead) with the weapon in the given hand, by the
// weapon's attack capability flags; -1 when it can't attack that way.
// WBRE_EQUIV _ZNK5Agent23get_attack_action_meleeEiiRiS0_: block order and register choice differ (same size, 1064 bytes)
void Agent::get_attack_action_melee(int hand, int dir, int &ready_action, int &release_action) const
{
    ready_action = -1;
    release_action = -1;
    int item = get_weapon_item(hand).item_id;
    if (item == -1)
    {
        if (dir == 2)
        {
            ready_action = 205;
            release_action = 206;
        }
        else if (dir == 3)
        {
            ready_action = 210;
            release_action = 211;
        }
        else if (dir == 0)
        {
            ready_action = 215;
            release_action = 216;
        }
        else
        {
            ready_action = 200;
            release_action = 201;
        }
        return;
    }
    int shield = get_weapon_item(1).item_id;
    unsigned long long caps = item_kinds[item].capabilities;
    if (horse_agent_no == -1)
    {
        if (dir == 0)
        {
            if ((caps & 0x10) && shield == -1)
            {
                ready_action = 230;
                release_action = 231;
            }
            else if ((caps & 0x100) && shield == -1)
            {
                ready_action = 295;
                release_action = 296;
            }
            else if (caps & 1)
            {
                ready_action = 240;
                release_action = 241;
            }
            else if (caps & 0x4000000)
            {
                ready_action = 250;
                release_action = 251;
            }
            else if (caps & 0x80000000000000ULL)
            {
                ready_action = 489;
                release_action = 490;
            }
        }
        else if (dir == 1)
        {
            if ((caps & 0x40) && shield == -1)
            {
                ready_action = 220;
                release_action = 221;
            }
            else if ((caps & 0x400) && shield == -1)
            {
                ready_action = 305;
                release_action = 306;
            }
            else if (caps & 4)
            {
                ready_action = 255;
                release_action = 256;
            }
        }
        else if (dir == 2)
        {
            if ((caps & 0x80) && shield == -1)
            {
                ready_action = 225;
                release_action = 226;
            }
            else if ((caps & 0x800) && shield == -1)
            {
                ready_action = 300;
                release_action = 301;
            }
            else if (caps & 8)
            {
                ready_action = 260;
                release_action = 261;
            }
        }
        else if (dir == 3)
        {
            if ((caps & 0x20) && shield == -1)
            {
                ready_action = 235;
                release_action = 236;
            }
            else if ((caps & 0x200) && shield == -1)
            {
                ready_action = 290;
                release_action = 291;
            }
            else if (caps & 2)
            {
                ready_action = 265;
                release_action = 266;
            }
            else if ((caps & 0x20000000000000ULL) && shield == -1)
            {
                ready_action = 478;
                release_action = 479;
            }
            else if (caps & 0x40000000000000ULL)
            {
                ready_action = 484;
                release_action = 485;
            }
        }
    }
    else
    {
        if (dir == 0)
        {
            if (caps & 1)
            {
                ready_action = 245;
                release_action = 246;
            }
            else if (caps & 0x4000000)
            {
                ready_action = 250;
                release_action = 251;
            }
        }
        else if (dir == 2)
        {
            if (caps & 0x1000000)
            {
                if (caps & 0x10000000000000ULL)
                {
                    ready_action = 285;
                    release_action = 286;
                }
                else
                {
                    ready_action = 275;
                    release_action = 276;
                }
            }
        }
        else if (dir == 1)
        {
            if (caps & 0x800000)
            {
                if (caps & 0x10000000000000ULL)
                {
                    ready_action = 280;
                    release_action = 281;
                }
                else
                {
                    ready_action = 270;
                    release_action = 271;
                }
            }
        }
        else if (dir == 3)
        {
            if (caps & 2)
            {
                ready_action = 265;
                release_action = 266;
            }
        }
    }
}

// Whether the weapon in the given hand can attack in direction dir (see
// get_attack_action_melee); bare hands can attack in any direction.
// WBRE_EQUIV _ZNK5Agent25check_attack_dir_validityEii: target tests the capability flags through merged/duplicated branches; 352 vs 488 bytes
bool Agent::check_attack_dir_validity(int hand, int dir) const
{
    int item = get_weapon_item(hand).item_id;
    if (item == -1)
        return true;
    int shield = get_weapon_item(1).item_id;
    unsigned long long caps = item_kinds[item].capabilities;
    if (horse_agent_no == -1)
    {
        if (dir == 0)
            return ((caps & 0x10) && shield == -1) || ((caps & 0x100) && shield == -1) || (caps & 1) ||
                   (caps & 0x4000000) || (caps & 0x80000000000000ULL);
        if (dir == 1)
            return ((caps & 0x40) && shield == -1) || ((caps & 0x400) && shield == -1) || (caps & 4);
        if (dir == 2)
            return ((caps & 0x80) && shield == -1) || ((caps & 0x800) && shield == -1) || (caps & 8);
        if (dir == 3)
            return ((caps & 0x20) && shield == -1) || ((caps & 0x200) && shield == -1) || (caps & 2) ||
                   ((caps & 0x20000000000000ULL) && shield == -1) || (caps & 0x40000000000000ULL);
        return false;
    }
    if (dir == 0)
        return (caps & 0x4000001) != 0;
    if (dir == 2)
        return (caps & 0x1000000) != 0;
    if (dir == 1)
        return (caps & 0x800000) != 0;
    if (dir == 3)
        return (caps & 2) != 0;
    return false;
}

// Ready/release actions for an attack with the weapon in the given hand:
// ranged weapons by their kind, melee ones by direction.
// WBRE_EQUIV _ZNK5Agent17get_attack_actionERKiS1_RiS2_: comparison tree order of the ranged kinds differs; 404 vs 419 bytes
void Agent::get_attack_action(const int &hand, const int &dir, int &ready_action, int &release_action) const
{
    ready_action = -1;
    release_action = -1;
    int item = get_weapon_item(hand).item_id;
    unsigned int ranged;
    if (item == -1 || (ranged = item_kinds[item].capabilities & 0xff000) == 0)
    {
        get_attack_action_melee(hand, dir, ready_action, release_action);
        return;
    }
    switch (ranged)
    {
    case 0x1000:
        ready_action = 178;
        release_action = 179;
        break;
    case 0x4000:
        ready_action = 182;
        release_action = 183;
        break;
    case 0x70000:
        if (alt_crossbow_stance)
        {
            ready_action = 471;
            release_action = 472;
        }
        else
        {
            ready_action = 194;
            release_action = 195;
        }
        break;
    case 0x80000:
        ready_action = 197;
        release_action = 198;
        break;
    case 0x10000:
        ready_action = 192;
        release_action = 193;
        break;
    case 0x20000:
        ready_action = 188;
        release_action = 189;
        break;
    case 0x30000:
        ready_action = 190;
        release_action = 191;
        break;
    case 0x40000:
        ready_action = 186;
        release_action = 187;
        break;
    }
}

// Ready/release actions for defending in the direction given by dir_flags
// (0x10000 up, 0x2000 right, 0x4000 left, else down): shield block with a
// shield, a parry by the weapon's parry capability, else a bare-hand block.
// WBRE_EQUIV _ZNK5Agent17get_defend_actionERKiRiS2_: order of the capability load and block layout differ (same size, 662 bytes)
void Agent::get_defend_action(const int &dir_flags, int &ready_action, int &release_action) const
{
    ready_action = -1;
    release_action = -1;
    int item = get_weapon_item(0).item_id;
    unsigned long long caps = 0;
    if (item != -1)
        caps = item_kinds[item].capabilities;
    get_weapon_item(1);
    if (get_weapon_item(1).item_id > 0)
    {
        ready_action = 319;
        release_action = 320;
        return;
    }
    if (item < 1)
    {
        ready_action = 310;
        release_action = 311;
        return;
    }
    if (dir_flags & 0x10000)
    {
        if (caps & 0x10000000000ULL)
        {
            ready_action = 344;
            release_action = 345;
        }
        else if (caps & 0x100000000000ULL)
        {
            ready_action = 324;
            release_action = 325;
        }
        else if (caps & 0x1000000000000ULL)
        {
            ready_action = 364;
            release_action = 365;
        }
    }
    else if (dir_flags & 0x2000)
    {
        if (caps & 0x10000000000ULL)
        {
            ready_action = 354;
            release_action = 355;
        }
        else if (caps & 0x100000000000ULL)
        {
            ready_action = 334;
            release_action = 335;
        }
        else if (caps & 0x1000000000000ULL)
        {
            ready_action = 374;
            release_action = 375;
        }
    }
    else if (dir_flags & 0x4000)
    {
        if (caps & 0x10000000000ULL)
        {
            ready_action = 359;
            release_action = 360;
        }
        else if (caps & 0x100000000000ULL)
        {
            ready_action = 339;
            release_action = 340;
        }
        else if (caps & 0x1000000000000ULL)
        {
            ready_action = 379;
            release_action = 380;
        }
    }
    else
    {
        if (caps & 0x10000000000ULL)
        {
            ready_action = 349;
            release_action = 350;
        }
        else if (caps & 0x100000000000ULL)
        {
            ready_action = 329;
            release_action = 330;
        }
        else if (caps & 0x1000000000000ULL)
        {
            ready_action = 369;
            release_action = 370;
        }
    }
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

// Team index of an agent's group_no_client, clamped to 7 (single player) or
// 250 (multiplayer).
static inline unsigned int clamped_team(unsigned int t)
{
    if (!basic_game.mode)
    {
        if (t > 7)
            t = 7;
    }
    else if (t > 250)
        t = 250;
    return t;
}

// Clear the special class of every agent of our team whose special group has
// no valid leader and whose default group (by troop class) is led by us.
// WBRE_EQUIV _ZN5Agent39clear_agent_special_classes_with_leaderEv: loop layout and register allocation differ
void Agent::clear_agent_special_classes_with_leader()
{
    Mission *mission = cur_mission;
    unsigned int t = clamped_team(group_no_client);
    for (int i = cur_mission->agents.first(); i < cur_mission->agents.num; cur_mission->agents.next(i))
    {
        Agent &agent = cur_mission->agents[i];
        if (t == clamped_team(agent.group_no_client) && agent.special_class >= 0)
        {
            Group_orders *groups = mission->teams[t].groups;
            if (!cur_mission->agents.is_valid(groups[agent.special_class].field_0) && agent.troop_no >= 0 &&
                no == groups[cur_game->troop_kinds[agent.troop_no].troop_class].field_0)
                agent.clear_special_class();
        }
    }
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

void Agent::readjust_position_delta(const float &dt)
{
    float *p = position_delta.v;
    for (int i = 0; i < 3; i++, p++)
    {
        float &v = *p;
        if (v < -0.3f)
            v = -0.3f;
        else if (v > 0.3f)
            v = 0.3f;
        if (v < -0.001f)
        {
            if (i == 2)
                v *= (v - 0.7f) * 5.0f * dt + 1.0f;
            else
                v += (1.0f - v) * dt;
            if (v > 0.0f)
                v = 0.0f;
        }
        else if (v > 0.001f)
        {
            v -= (v + 1.0f) * dt;
            if (v < 0.0f)
                v = 0.0f;
        }
        else
            v = 0.0f;
    }
}

// A group's leader: the agent with the highest score in multiplayer, else the
// highest level (heroes +50); agents not under AI control (players) always win.
class Agent_group_class
{
  public:
    bool is_new_leader_better(const int &agent_no) const;

    int leader_agent_no; // 0x00
    char pad_04[0x5c - 0x04];
    int field_5c; // 0x5c
    char pad_60[0x10c0 - 0x60];
};

class Agent_group
{
  public:
    void set_class_leader_agent_id(const int &class_idx, const int &agent_id);
    void listen_none(const int &agent_no);
    void listen_all(const int &agent_no, const bool &flag);
    void filter_class(const int &agent_no, const int &class_idx, const bool &flag);
    bool is_valid_group();

    int field_0;                            // 0x00 group id
    std::vector<Agent_group_class> classes; // 0x08
};

static void send_change_class_leader(Agent_group *group, const int &class_idx, const int &agent_id)
{
    MPL_event event;
    network_manager.get_change_class_leader_event(event, class_idx, agent_id);
    multiplayer_data.players[group->field_0].add_event_to_send(event);
}

bool Agent_group::is_valid_group()
{
    if (!basic_game.mode)
        return field_0 <= 7;
    if (field_0 == 250)
        return true;
    return (int)multiplayer_data.players[field_0].state == 2;
}

void Agent_group::set_class_leader_agent_id(const int &class_idx, const int &agent_id)
{
    Agent_group_class *cls = &classes[class_idx];
    if (agent_id == cls->leader_agent_no)
        return;
    cls->leader_agent_no = agent_id;
    if (agent_id != -1)
        cls->field_5c = agent_id;
    if ((unsigned)(basic_game.mode - 2) <= 1 && field_0 <= 249)
        send_change_class_leader(this, class_idx, agent_id);
}

// Clears the leader of every class led by agent agent_no.
void Agent_group::listen_none(const int &agent_no)
{
    for (int i = 0; i < classes.size(); i++)
    {
        if (agent_no == classes[i].leader_agent_no)
            set_class_leader_agent_id(i, -1);
    }
}

// WBRE_WIP _ZN11Agent_group10listen_allERKiRKb: out of batch; reconstructed from disasm, codegen unverified
// Like listen_none, but picks a new leader for every class led by agent_no (or all
// classes when not a server), using is_new_leader_better to rank candidates.
void Agent_group::listen_all(const int &agent_no, const bool &flag)
{
    if (basic_game.mode)
    {
        for (int i = 0; i < 2; i++)
        {
            if (classes[i].is_new_leader_better(agent_no))
                set_class_leader_agent_id(i, agent_no);
        }
        return;
    }
    for (int i = 0; i < 8; i++)
    {
        if (classes[i].is_new_leader_better(agent_no))
            set_class_leader_agent_id(i, agent_no);
    }
    if (!flag)
    {
        for (int i = 0; i < (int)classes.size(); i++)
        {
            if (classes[i].leader_agent_no == agent_no)
                set_class_leader_agent_id(i, -1);
        }
    }
}

// Reassigns the leadership of class class_idx after agent_no interacts with it.
// class_idx < 9: the class must exist; if the flag is clear the agent no longer
// leads anything (listen_none), then the class keeps the agent as leader when
// is_new_leader_better. class_idx >= 9: -1 clears, otherwise listen_all.
void Agent_group::filter_class(const int &agent_no, const int &class_idx, const bool &flag)
{
    if ((unsigned)class_idx < 9)
    {
        int cls = class_idx;
        if (!flag)
        {
            listen_none(agent_no);
            cls = class_idx;
        }
        if (classes[cls].is_new_leader_better(agent_no))
            set_class_leader_agent_id(class_idx, agent_no);
    }
    else if (class_idx < 0)
        listen_none(agent_no);
    else
    {
        bool b = false;
        listen_all(agent_no, b);
    }
}

bool Agent_group_class::is_new_leader_better(const int &agent_no) const
{
    if (!cur_mission->agents.is_valid(leader_agent_no) || !cur_mission->agents[leader_agent_no].is_alive())
        return true;
    const Agent &candidate = cur_mission->agents[agent_no];
    const Agent &leader = cur_mission->agents[leader_agent_no];
    if (!basic_game.mode)
    {
        int candidate_score = 0;
        if (candidate.troop_no >= 0)
        {
            const Troop_kind &t = cur_game->troop_kinds[candidate.troop_no];
            candidate_score = t.level;
            if (t.flags & 0x10)
                candidate_score += 50;
        }
        if (candidate.controller != 1)
            candidate_score += 1000;
        int leader_score = 0;
        if (leader.troop_no >= 0)
        {
            const Troop_kind &t = cur_game->troop_kinds[leader.troop_no];
            leader_score = t.level;
            if (t.flags & 0x10)
                leader_score += 50;
        }
        if (leader.controller != 1)
            leader_score += 1000;
        return leader_score + 10 < candidate_score;
    }
    int candidate_score = candidate.controller == 1 ? 0 : 1000;
    int leader_score = leader.controller == 1 ? 0 : 1000;
    if (candidate.player_no >= 0)
        candidate_score = multiplayer_data.players[candidate.player_no].score;
    if (leader.player_no >= 0)
        leader_score = multiplayer_data.players[leader.player_no].score;
    return leader_score + 5 < candidate_score;
}

void Agent::change_attack_dir_on_chamber_block() {}

void Agent::setup_action_channels() {}

void Agent::refresh_label() {}

void Agent::set_group_no_client(const int &group_no)
{
    group_no_client = group_no;
}

int Agent::get_wielded_item(const int &hand) const
{
    return wielded[hand];
}

void Agent::get_ground_height_at(const rglVec3 &pos, float &height, rglQuad *&quad)
{
    cur_mission->scene->get_ground_height_at(pos, height, quad);
}

void Agent::stop_running_away()
{
    ai_state = 4;
    decide_ai_simple_behavior();
}

void Agent::set_hit_points(const float &v)
{
    float f = v;
    hit_points_f = f;
    hit_points_i = (int)ceilf(f);
}

int Agent::get_weapon_item_props(int hand) const
{
    Item item = get_weapon_item(hand);
    if (item.item_id < 0)
        return 0;
    return (int)item_kinds[item.item_id].properties;
}

// True when the action is one of the musket-ready actions (bits 0 and 12 of
// the 0x9001 mask, offset from 0xb6, i.e. actions 0xb6 and 0xc2).
void Agent::set_hit_points_client(const int &hp)
{
    float f = (float)hp;
    hit_points_f = f;
    hit_points_i = (int)ceilf(f);
}

bool Agent::is_neutral(const Agent &other) const
{
    if (is_enemy(other))
        return false;
    return !is_friend(other);
}

void Agent::set_ai_move_mode_hold()
{
    field_8b6c = 0;
    field_8b64 = 0;
    num_path_points = 0;
    field_8b58 = 0;
    field_a78 = 0;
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

// Tail-call helpers (defined elsewhere in this TU); forward declarations let
// the small Agent methods above emit a jmp (tail call) without inlining.
static int get_class_detail(const Agent *agent);
static void process_ai_path_detail(Agent *agent, const bool *flag);
static void update_position_grid_index_detail(Agent *agent);

int Agent::get_class() const
{
    if (special_class < 0)
        return get_class_detail(this);
    return special_class;
}

void Agent::process_ai_path(bool const &flag)
{
    if (field_8b58 != 0 && (field_8b6c & 3) != 0)
        process_ai_path_detail(this, &flag);
}

void Agent::set_next_action_0_client(const int &action)
{
    int slot = 0;
    set_next_action_client(slot, action);
}

void Agent::set_next_action_1_client(const int &action)
{
    int slot = 1;
    set_next_action_client(slot, action);
}

void Agent::set_item_0_id_client(const int &item_id)
{
    int slot = 0;
    set_item_id_aux(slot, item_id);
}

void Agent::set_item_1_id_client(const int &item_id)
{
    int slot = 1;
    set_item_id_aux(slot, item_id);
}

void Agent::set_item_2_id_client(const int &item_id)
{
    int slot = 2;
    set_item_id_aux(slot, item_id);
}

void Agent::set_item_3_id_client(const int &item_id)
{
    int slot = 3;
    set_item_id_aux(slot, item_id);
}

void Agent::set_item_alternative_usage_0_client(const int &usage)
{
    int slot = 0;
    set_item_alternative_usage_client(slot, usage);
}

void Agent::set_item_alternative_usage_1_client(const int &usage)
{
    int slot = 1;
    set_item_alternative_usage_client(slot, usage);
}

void Agent::set_item_alternative_usage_2_client(const int &usage)
{
    int slot = 2;
    set_item_alternative_usage_client(slot, usage);
}

void Agent::set_item_alternative_usage_3_client(const int &usage)
{
    int slot = 3;
    set_item_alternative_usage_client(slot, usage);
}

void Agent::set_item_0_item_flags_client(const int &flags)
{
    int slot = 0;
    set_item_flags_aux(slot, flags);
}

void Agent::set_item_1_item_flags_client(const int &flags)
{
    int slot = 1;
    set_item_flags_aux(slot, flags);
}

void Agent::set_item_2_item_flags_client(const int &flags)
{
    int slot = 2;
    set_item_flags_aux(slot, flags);
}

void Agent::set_item_3_item_flags_client(const int &flags)
{
    int slot = 3;
    set_item_flags_aux(slot, flags);
}

void Agent::tick_ai(const float &dt)
{
    pre_target_agent_position.field_20 = 0;
    pre_target_agent_position.field_1c = 0;
    field_8bf8 = 0;
    if (status == 1)
        tick_ai_detail(this, &dt);
    else
        field_8bfc = 0;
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

bool Agent::is_defend_action(int const &action) const
{
    switch (action)
    {
    default:
        return false;
    case 0x136:
    case 0x13f:
    case 0x144:
    case 0x149:
    case 0x14e:
    case 0x153:
    case 0x158:
    case 0x15d:
    case 0x162:
    case 0x167:
    case 0x16c:
    case 0x171:
    case 0x176:
    case 0x17b:
        return true;
    }
}

void Agent::update_position_grid_index()
{
    if ((unsigned)(basic_game.mode - 2) <= 1)
        update_position_grid_index_detail(this);
}

void Agent::handle_pushes()
{
    if (!field_91d0)
        return;
    field_91d0 = 0;
    if (type == 0)
        handle_pushes_detail(this);
}

void Agent::check_musket_behaviour(int hand, Item &item, float p3, float p4, float p5)
{
    if (!module_ini_options.field_188 || hand != 9 || !(p4 < p5))
        return;
    check_musket_detail(this, item, p3);
}

void Agent::show_head()
{
    if (entity_ptrs[0])
        *(int *)((char *)entity_ptrs[0] + 0x108) = 0xffff;
    if (entity_ptrs[1])
        *(int *)((char *)entity_ptrs[1] + 0x108) = 0xffff;
    if (entity_ptrs[2])
        *(int *)((char *)entity_ptrs[2] + 0x108) = 0xffff;
    if (entity_ptrs[3])
        *(int *)((char *)entity_ptrs[3] + 0x108) = 0xffff;
    if (entity_ptrs[21])
        *(int *)((char *)entity_ptrs[21] + 0x108) = 0xffff;
    void *obj = entity_ptrs[4];
    if (obj)
    {
        int item_id = item_slot[5].item_id;
        if (item_id >= 0 && (item_kinds[item_id].properties & 0x8080000000ULL))
        {
            char *begin = *(char **)((char *)obj + 0x48);
            char *end = *(char **)((char *)obj + 0x50);
            if ((unsigned long)(end - begin) > 0x17)
            {
                void *p = *(void **)((char *)begin + 0x10);
                *(int *)((char *)p + 0x2b8) = 0xffff;
            }
        }
    }
}

void Agent::hide_head()
{
    if (entity_ptrs[0])
        *(int *)((char *)entity_ptrs[0] + 0x108) = 0x2000;
    if (entity_ptrs[1])
        *(int *)((char *)entity_ptrs[1] + 0x108) = 0x2000;
    if (entity_ptrs[2])
        *(int *)((char *)entity_ptrs[2] + 0x108) = 0x2000;
    if (entity_ptrs[3])
        *(int *)((char *)entity_ptrs[3] + 0x108) = 0x2000;
    if (entity_ptrs[21])
        *(int *)((char *)entity_ptrs[21] + 0x108) = 0x2000;
    void *obj = entity_ptrs[4];
    if (obj)
    {
        int item_id = item_slot[5].item_id;
        if (item_id >= 0 && (item_kinds[item_id].properties & 0x8080000000ULL))
        {
            char *begin = *(char **)((char *)obj + 0x48);
            char *end = *(char **)((char *)obj + 0x50);
            if ((unsigned long)(end - begin) > 0x17)
            {
                void *p = *(void **)((char *)begin + 0x10);
                *(int *)((char *)p + 0x2b8) = 0x2000;
            }
        }
    }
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

// Whether this agent was updated by the server this tick: horses and horses'
// riders are always updated (their positions come from the server), while
// other human agents are only updated in modes 0 and 2.

// Clear the input pointer, all entity pointer slots, and (if this agent is
// the player on a server) re-show the head entities that were hidden by
// update_weapon_meshes.
void Agent::clear_entity_and_meta_mesh_refs_after_removal()
{
    input = 0;
    if (no == cur_mission->player_agent_no)
    {
        if (basic_game.mode != 0)
            show_head();
    }
    for (int i = 0; i < 28; i++)
        entity_ptrs[i] = 0;
}

// Record a blow: clamp damage to 1000, compute damage if the flag is set,
// and store the blow if it is more severe than the last one recorded.
// WBRE_EQUIV _ZNK5Agent19compute_blow_damageER4Blow: instruction scheduling of the three random rolls and the armour-index zero differ (487 vs 500 insns)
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

// Eases the agent's slope towards the pitch of the ground quad along the
// facing direction; except on steep-allowed quads (flag 0x10) it is limited
// to +-0.34 rad. Horses and other non-human agents only.
// WBRE_EQUIV _ZN5Agent13compute_slopeEf: register allocation differs
void Agent::compute_slope(float dt)
{
    if (type == 0 || !ground_quad)
        return;
    const rglVec3 &n = ground_quad->vertices[4];
    float cx = n.y * facing.z - n.z * facing.y;
    float cy = n.z * facing.x - facing.z * n.x;
    float cz = facing.y * n.x - facing.x * n.y;
    float dx = n.y * cz - n.z * cy;
    float dy = n.z * cx - cz * n.x;
    float dz = cy * n.x - cx * n.y;
    float len = sqrtf(dz * dz + (dy * dy + dx * dx));
    float s = 0.0f;
    if (len > 1e-10f)
        s = 1.0f / len * dz;
    float target = asinf(s);
    slope += (target - slope) * 8.0f * dt;
    if (!(ground_quad->flags & 0x10))
    {
        if (slope < -0.34f)
            slope = -0.34f;
        else
            slope = slope >= 0.34f ? 0.34f : slope;
    }
}

// Sets the look pitch (sine, limited to +-0.999) and rescales the horizontal
// part of the look direction to keep it unit length.
void Agent::set_look_dir_z_server(const float &z)
{
    look_dir.z = z < -0.999f ? -0.999f : (z >= 0.999f ? 0.999f : z);
    float h = sqrtf(look_dir.x * look_dir.x + look_dir.y * look_dir.y);
    float t = sqrtf(1.0f - look_dir.z * look_dir.z);
    if (h < t - 1e-7f || t + 1e-7f < h)
    {
        if (h > 1e-9f)
        {
            float s = t / h;
            look_dir.x *= s;
            look_dir.y *= s;
        }
        else
        {
            look_dir.y = t;
            look_dir.x = 0.0f;
        }
    }
}

// Client side of set_look_dir_z_server: the pitch change is also taken
// off the pending look pitch.
// WBRE_EQUIV _ZN5Agent21set_look_dir_z_clientERKf: the target has a stack guard and a different block layout
void Agent::set_look_dir_z_client(const float &z)
{
    look_pitch += look_dir.z - z;
    look_dir.z = z < -0.999f ? -0.999f : (z >= 0.999f ? 0.999f : z);
    float h = sqrtf(look_dir.x * look_dir.x + look_dir.y * look_dir.y);
    float t = sqrtf(1.0f - look_dir.z * look_dir.z);
    if (h < t - 1e-7f || t + 1e-7f < h)
    {
        if (h > 1e-9f)
        {
            float s = t / h;
            look_dir.x *= s;
            look_dir.y *= s;
        }
        else
        {
            look_dir.y = t;
            look_dir.x = 0.0f;
        }
    }
}

// Sets the movement direction angle (wrapped to [-pi, pi]) and facing, and
// moves the change into the pending face heading.
void Agent::set_movement_dirf_client(const float &angle)
{
    float old = face_angle;
    face_angle = angle;
    while (face_angle < -3.1415927f)
        face_angle += 6.2831855f;
    while (face_angle > 3.1415927f)
        face_angle -= 6.2831855f;
    float s;
    float c;
    sincosf(face_angle, &s, &c);
    facing.z = 0.0f;
    facing.y = s * 0.0f + c;
    facing.x = c * 0.0f - s;
    float d = old - face_angle;
    while (d > 3.1415927f)
        d -= 6.2831855f;
    while (d < -3.1415927f)
        d += 6.2831855f;
    face_heading += d;
}

// Sets the look direction angle (clamped to +-100 pi, then wrapped), tracks
// how fast the look is turning, keeps the look pitch and moves the change
// into the pending look yaw.
// WBRE_EQUIV _ZN5Agent20set_look_dirf_serverERKf: register allocation differs
void Agent::set_look_dirf_server(const float &angle)
{
    float old = look_yaw_extra;
    float d = old - angle;
    while (d > 3.1415927f)
        d -= 6.2831855f;
    while (d < -3.1415927f)
        d += 6.2831855f;
    look_yaw += d;
    look_yaw_extra = angle < -314.15927f ? -314.15927f : (angle > 314.15927f ? 314.15927f : angle);
    float now = (float)(long long)rgl_cur_msec[2] / 100000.0f;
    float elapsed = now - look_turn_time;
    look_turn_time = now;
    float decay = (0.5f - elapsed) * 2.0f;
    decay = decay < 0.0f ? 0.0f : decay;
    look_turn_rate = decay * look_turn_rate + fabsf(old - look_yaw_extra) * rgl_dt[2];
    look_turn_rate = look_turn_rate > 1.0f ? 1.0f : look_turn_rate;
    while (look_yaw_extra < -3.1415927f)
        look_yaw_extra += 6.2831855f;
    while (look_yaw_extra > 3.1415927f)
        look_yaw_extra -= 6.2831855f;
    float s;
    float c;
    sincosf(look_yaw_extra, &s, &c);
    look_dir.x = c * 0.0f - s;
    look_dir.y = s * 0.0f + c;
    look_dir.z = look_dir.z < -0.999f ? -0.999f : (look_dir.z >= 0.999f ? 0.999f : look_dir.z);
    float h = sqrtf(look_dir.x * look_dir.x + look_dir.y * look_dir.y);
    float t = sqrtf(1.0f - look_dir.z * look_dir.z);
    if (h < t - 1e-7f || t + 1e-7f < h)
    {
        if (h > 1e-9f)
        {
            float k = t / h;
            look_dir.x *= k;
            look_dir.y *= k;
        }
        else
        {
            look_dir.y = t;
            look_dir.x = 0.0f;
        }
    }
}

// Client side of set_look_dirf_server: the yaw change is taken after the
// angle is clamped and wrapped.
// WBRE_EQUIV _ZN5Agent20set_look_dirf_clientERKf: register allocation differs
void Agent::set_look_dirf_client(const float &angle)
{
    float old = look_yaw_extra;
    look_yaw_extra = angle < -314.15927f ? -314.15927f : (angle > 314.15927f ? 314.15927f : angle);
    float now = (float)(long long)rgl_cur_msec[2] / 100000.0f;
    float elapsed = now - look_turn_time;
    look_turn_time = now;
    float decay = (0.5f - elapsed) * 2.0f;
    decay = decay < 0.0f ? 0.0f : decay;
    look_turn_rate = decay * look_turn_rate + fabsf(old - look_yaw_extra) * rgl_dt[2];
    look_turn_rate = look_turn_rate > 1.0f ? 1.0f : look_turn_rate;
    while (look_yaw_extra < -3.1415927f)
        look_yaw_extra += 6.2831855f;
    while (look_yaw_extra > 3.1415927f)
        look_yaw_extra -= 6.2831855f;
    float s;
    float c;
    sincosf(look_yaw_extra, &s, &c);
    look_dir.x = c * 0.0f - s;
    look_dir.y = s * 0.0f + c;
    look_dir.z = look_dir.z < -0.999f ? -0.999f : (look_dir.z >= 0.999f ? 0.999f : look_dir.z);
    float h = sqrtf(look_dir.x * look_dir.x + look_dir.y * look_dir.y);
    float t = sqrtf(1.0f - look_dir.z * look_dir.z);
    if (h < t - 1e-7f || t + 1e-7f < h)
    {
        if (h > 1e-9f)
        {
            float k = t / h;
            look_dir.x *= k;
            look_dir.y *= k;
        }
        else
        {
            look_dir.y = t;
            look_dir.x = 0.0f;
        }
    }
    float d = old - look_yaw_extra;
    while (d > 3.1415927f)
        d -= 6.2831855f;
    while (d < -3.1415927f)
        d += 6.2831855f;
    look_yaw += d;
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

// FMOD channel callback for agent voices (the channel's user data is the
// agent number): forgets the channel when its sound ends.
// WBRE_EQUIV _ZN5Agent14voice_callbackEP12FMOD_CHANNEL25FMOD_CHANNEL_CALLBACKTYPEPvS3_: register allocation differs
FMOD_RESULT Agent::voice_callback(FMOD_CHANNEL *channel, FMOD_CHANNEL_CALLBACKTYPE type, void *ud1, void *ud2)
{
    void *user_data;
    ((FMOD::Channel *)channel)->getUserData(&user_data);
    int agent_no = (int)(long)user_data;
    if (cur_mission && agent_no >= 0 && agent_no < cur_mission->agents.num_allocated)
    {
        Agent &agent = cur_mission->agents[agent_no];
        if (agent.valid)
        {
            int index;
            ((FMOD::Channel *)channel)->getIndex(&index);
            if (agent.voice_channel_a == index && type == 0)
                agent.voice_channel_a = -1;
            if (agent.voice_channel_b == index && type == 0)
                agent.voice_channel_b = -1;
        }
    }
    return 0;
}

// Turns the movement direction towards the look direction, faster for the
// player (and when the look is already ahead), keeping it horizontal.
// WBRE_EQUIV _ZN5Agent28match_move_dir_with_look_dirEf: register allocation differs
void Agent::match_move_dir_with_look_dir(float dt)
{
    float rate = (controller & ~2) ? 3.0f : 6.0f;
    float dot = look_dir.x * facing.x + look_dir.y * facing.y + look_dir.z * facing.z;
    float extra = dot > 0.0f ? dot * 5.0f : 0.0f;
    float s = (extra + rate) * dt;
    float x = look_dir.x * s + facing.x;
    float y = facing.y + look_dir.y * s;
    float z = s * look_dir.z + facing.z;
    float len = sqrtf(z * z + (y * y + x * x));
    if (len > 1e-10f)
    {
        float inv = 1.0f / len;
        x *= inv;
        y *= inv;
    }
    else
    {
        x = 0.0f;
        y = 1.0f;
    }
    facing.x = x;
    facing.y = y;
    facing.z = 0.0f;
    len = sqrtf(facing.x * facing.x + facing.y * facing.y + facing.z * facing.z);
    if (len > 1e-10f)
    {
        float inv = 1.0f / len;
        facing.x *= inv;
        facing.y *= inv;
        facing.z *= inv;
    }
    else
    {
        facing.x = 0.0f;
        facing.y = 1.0f;
        facing.z = 0.0f;
    }
    face_angle = atan2f(-facing.x, facing.y);
}

// WBRE_EQUIV _ZN5Agent14handle_turningERKf: register allocation and block order differ
float Agent::handle_turning(const float &dt)
{
    float old_angle = face_angle;
    if (status - 4U <= 1 || action_slot[0].state == 0x8d || action_slot[0].channel == 0x8d)
        return face_angle - old_angle;
    if ((float)(long long)(rgl_cur_msec[integrate_timer_type] - integrate_msec) / 100000.0f < 0.0f)
        return face_angle - old_angle;
    if (action_slot[0].state - 0x14U <= 4)
        return face_angle - old_angle;
    if (controller == 2)
    {
        if (horse_agent_no != -1)
            return face_angle - old_angle;
        if (basic_game.mode != 0)
        {
            float dir = look_yaw_extra;
            set_movement_dirf_restricted(dir, dt);
            return face_angle - old_angle;
        }
        if (face_look_dir)
        {
            float a = look_yaw_extra;
            face_angle = a;
            while (a < -3.1415927f)
            {
                a += 6.2831855f;
                face_angle = a;
            }
            while (a > 3.1415927f)
            {
                a -= 6.2831855f;
                face_angle = a;
            }
            float s, c;
            sincosf(a, &s, &c);
            facing.z = 0;
            facing.y = s * 0.0f + c;
            facing.x = 0.0f * c - s;
            return face_angle - old_angle;
        }
        if (agent_class == 0 && field_90a0 == 0 && !(agent_flags & 0xfffffeff00000000ULL) &&
            !alt_crossbow_stance)
            return face_angle - old_angle;
    }
    else
    {
        if (type == 1 || horse_agent_no != -1)
            return face_angle - old_angle;
        if (basic_game.mode != 0 && (basic_game.mode == 1 || controller == 0))
        {
            float dir = look_yaw_extra;
            set_movement_dirf_restricted(dir, dt);
            return face_angle - old_angle;
        }
    }
    match_move_dir_with_look_dir(dt);
    return face_angle - old_angle;
}

// Quiver mesh layout as touched here: a meta mesh holds per-LOD mesh lists
// whose ammo-count vertex keys bound how many projectiles are drawn.
struct Quiver_mesh
{
    char pad_0[0xb0];
    Quiver_mesh *original; // 0x0b0
    char pad_b8[0x231 - 0xb8];
    char is_original; // 0x231
    char pad_232[0x25c - 0x232];
    float shown_count; // 0x25c
    char pad_260[0x268 - 0x260];
    int *key_counts; // 0x268
    int num_keys;    // 0x270
};

struct Quiver_mesh_list
{
    Quiver_mesh **begin;
    Quiver_mesh **end;
    Quiver_mesh **cap;
};

struct Quiver_meta_mesh
{
    char pad_0[0xc];
    int field_c; // 0x0c
    char pad_10[0x48 - 0x10];
    Quiver_mesh_list lods[5]; // 0x48
    int num_lods;             // 0xc0
};

// Shows as many projectiles in each quiver mesh as the slot has left.
// WBRE_EQUIV _ZN5Agent20update_quiver_meshesEv: the inlined Item::max_ammo puts its bonus path out of line; register allocation differs
void Agent::update_quiver_meshes()
{
    for (int i = 0; i < 4; i++)
    {
        Item &item = item_slot[i];
        if (item.item_id < 0)
            continue;
        int type = item_kinds[item.item_id].properties & 0xff;
        if (!(type == 5 || type == 6 || type == 10))
            continue;
        Quiver_meta_mesh *meta = (Quiver_meta_mesh *)entity_ptrs[17 + i];
        if (!meta)
            continue;
        int left = item.max_ammo() - (item.cur_ammo & 0xff);
        void *held = entity_ptrs[9 + i];
        if (held && *(int *)((char *)held + 0x108))
            left += (type == 6) - 1;
        meta->field_c = 0;
        float limit = (float)((left * 5 + 5) * 2);
        int num_lods = meta->num_lods;
        for (int j = 0; j < num_lods; j++)
        {
            Quiver_mesh **end = meta->lods[j].end;
            for (Quiver_mesh **p = meta->lods[j].begin; p < end; p++)
            {
                Quiver_mesh *mesh = *p;
                Quiver_mesh *orig = mesh;
                while (!orig->is_original)
                    orig = orig->original;
                if (orig->num_keys > 0)
                {
                    float n = (float)orig->key_counts[orig->num_keys - 1];
                    mesh->shown_count = n < limit ? n : limit;
                }
            }
        }
    }
}

// Weapon proficiency slot used by an item type (one-handed, two-handed,
// polearm, archery, crossbow, throwing, firearm).
static inline int proficiency_index(int type)
{
    if (type == 8)
        return 3;
    if (type == 9)
        return 4;
    if (type == 10)
        return 5;
    if (type == 16 || type == 17)
        return 6;
    if (type == 4)
        return 2;
    return type != 2;
}

// Normalised walking direction from the movement inputs, slowed for walking
// backwards and, with the module option set, by the aiming action and the
// wielded ranged weapon's proficiency.
// WBRE_EQUIV _ZNK5Agent21get_straight_velocityER7rglVec2: register allocation and block layout differ
void Agent::get_straight_velocity(rglVec2 &v) const
{
    bool slow = false;
    long item_id = -1;
    if (module_ini_options.field_18c)
    {
        int a = action_slot[1].state;
        slow = a == 0xb6 || a == 0xc2 || a == 0xc5;
        item_id = -1;
        if (wielded[0] >= 0 &&
            (a == 0xc7 || (a >= 0xb8 && a <= 0xb9) || a == 0xc4 || (a >= 0x1d9 && a <= 0x1db) || a == 0x1e3))
            item_id = item_slot[wielded[0]].item_id;
    }
    float y = (float)sprint_energy;
    float x = (float)move_side;
    float len2 = y * y + x * x;
    if (len2 > 0.0f)
    {
        unsigned int restricted = (agent_flags >> 32) & 0x100;
        float inv = 1.0f / sqrtf(len2);
        y *= inv;
        x *= inv;
        if (y < -0.1f)
        {
            x *= 0.75f;
            y *= 0.75f;
            if (!slow)
            {
                if ((int)item_id >= 0)
                {
                    int idx = proficiency_index(item_kinds[item_id].properties & 0xff);
                    float p = (float)(int)cur_game->troop_kinds[troop_no].f2b8[idx] * 0.0015f;
                    if (p < 0.3f)
                    {
                        float f = p + 0.7f;
                        x *= f;
                        y *= f;
                    }
                }
                else if (restricted)
                {
                    x *= 0.7f;
                    y *= 0.7f;
                }
            }
            else
            {
                x *= 0.7f;
                y *= 0.7f;
            }
        }
        else if (slow || ((int)item_id < 0 && restricted))
        {
            x *= 0.6f;
            y *= 0.6f;
        }
        else if ((int)item_id >= 0)
        {
            int idx = proficiency_index(item_kinds[item_id].properties & 0xff);
            float p = (float)(int)cur_game->troop_kinds[troop_no].f2b8[idx] * 0.0015f;
            float f = p < 0.3f ? p + 0.6f : 0.9f;
            x *= f;
            y *= f;
        }
        else if (move_side != 0)
        {
            x *= 0.85f;
            y *= 0.85f;
        }
    }
    v.y = y;
    v.x = x;
}

// Client side: starts the attack the server asked for once the agent is free
// to act (no busy upper-body action, not stunned, attack input held).
// WBRE_EQUIV _ZN5Agent34handle_combat_actions_melee_clientERKf: the module-option check is laid out inline instead of out of line
void Agent::handle_combat_actions_melee_client(const float &dt)
{
    if (action_slot[1].state >= 0 && (action_slot[1].action_id & 0xfff) >= 10)
        return;
    if ((float)(long long)(rgl_cur_msec[stun_timer_type] - stun_msec) / 100000.0f < 0.0f)
        return;
    if (module_ini_options.field_1d4 && !(integrate_flag & 1) && horse_agent_no < 0)
        return;
    unsigned int high = agent_flags >> 32;
    if (!(high & 0x1e00) || (high & 0x3e000))
        return;
    attack_dir = next_attack_dir;
    if (!check_attack_dir_validity(0, next_attack_dir))
        return;
    if (next_attack_action == -1)
        return;
    attack_action = next_attack_action;
    attack_release = next_attack_release;
    int hand = 1;
    set_action_channel(hand, attack_action);
}

// Plays the rider's lower-body action matching the horse's gait and, with a
// couchable lance wielded, the lance-holding (or couched) upper-body action.
// WBRE_EQUIV _ZN5Agent24set_human_ride_animationEv: the gait switch is a compare chain, not a jump table
void Agent::set_human_ride_animation()
{
    if (horse_agent_no < 0)
        return;
    Agent &horse = cur_mission->agents[horse_agent_no];
    int state = horse.action_slot[0].state;
    int action;
    if (state == 0x22a)
        action = 0x7e;
    else if (state == 0x22b)
        action = 0x81;
    else if (state == 0x22c)
        action = 0x82;
    else if (state == 0x22d)
        action = 0x83;
    else if (state == 0x22f)
        action = 0x86;
    else if (state == 0x230)
        action = 0x88;
    else if (state == 0x231)
        action = 0x89;
    else if (state == 0x232)
        action = 0x8a;
    else if (state == 0x233)
        action = 0x8b;
    else
        action = 0x7d;
    int channel = 0;
    set_action_channel(channel, action);
    if (wielded[0] < 0)
        return;
    int item_id = item_slot[wielded[0]].item_id;
    if (item_id < 0 || !(item_kinds[item_id].properties & 0x80000000))
        return;
    if (couched_lance_ready && horse.kick_vel_y > 6.5f)
    {
        if (wielded[1] < 0 || item_slot[wielded[1]].item_id < 0 || field_a10)
            action = 0x85;
        else
            action = 0x84;
        channel = 1;
        set_action_channel(channel, action);
    }
    else
    {
        if (cur_mission->agents[horse_agent_no].action_slot[0].state == 0x229)
            action = 0x8e;
        else
            action = 0x7f;
        channel = 1;
        set_action_channel(channel, action);
        couched_lance_ready = 0;
    }
}

// Picks the attack direction from the movement-flag bits (high word of
// agent_flags): 0x1000 thrust, 0x800 overhead, 0x200 left, else bit 10.
static inline int attack_dir_from_flags(unsigned int high)
{
    if (high & 0x1000)
        return 0;
    if (high & 0x800)
        return 3;
    if (high & 0x200)
        return 2;
    return (high >> 10) & 1;
}

// Turns newly pressed (or recently changed) defend and attack direction
// bits into the next parry/attack actions, remembering when each was chosen.
// WBRE_EQUIV _ZN5Agent30check_attack_defense_directionEv: block layout and register allocation differ
void Agent::check_attack_defense_direction()
{
    unsigned int high = agent_flags >> 32;
    if (high & 0x1e000)
    {
        if (!(prev_flags_hi & 0x1e000))
        {
            int dir = high & 0x1e000;
            get_defend_action(dir, next_parry_action, next_parry_release);
            defend_msec = rgl_cur_msec[defend_timer_type];
        }
        else
        {
            bool refresh;
            if (module_ini_options.field_1e0)
            {
                float elapsed = (float)(long long)(rgl_cur_msec[defend_timer_type] - defend_msec) / 100000.0f;
                float limit = (unsigned)(basic_game.mode - 2) <= 1 ? 0.15f : 0.1f;
                refresh = limit > elapsed;
                if (!refresh && ((high ^ prev_flags_hi) & 0x1e000) && basic_game.mode == 1)
                {
                    high = (high & ~0x1e000u) | (prev_flags_hi & 0x1e000);
                    agent_flags = (agent_flags & 0xffffffffull) | ((unsigned long long)high << 32);
                }
            }
            else
            {
                float elapsed = (float)(long long)(rgl_cur_msec[defend_timer_type] - defend_msec) / 100000.0f;
                refresh = 0.1f > elapsed;
            }
            if (refresh)
            {
                int dir = high & 0x1e000;
                get_defend_action(dir, next_parry_action, next_parry_release);
            }
        }
        high = agent_flags >> 32;
    }
    bool defend_released = !(high & 0x1e000) && (prev_flags_hi & 0x1e000);
    if (high & 0x1e00)
    {
        if (!(prev_flags_hi & 0x1e00))
        {
            next_attack_dir = attack_dir_from_flags(high);
            int hand = 0;
            get_attack_action(hand, next_attack_dir, next_attack_action, next_attack_release);
            attack_msec = rgl_cur_msec[attack_timer_type];
        }
        else if (defend_released ||
                 0.13f > (float)(long long)(rgl_cur_msec[attack_timer_type] - attack_msec) / 100000.0f)
        {
            next_attack_dir = attack_dir_from_flags(high);
            int hand = 0;
            get_attack_action(hand, next_attack_dir, next_attack_action, next_attack_release);
        }
    }
    prev_flags_hi = agent_flags >> 32;
}

// Seconds elapsed on an rgl_cur_msec timer since msec.
static inline float trigger_elapsed(int timer_type, unsigned long msec)
{
    return (float)(long long)(rgl_cur_msec[timer_type] - msec) / 100000.0f;
}

// Runs the current mission template's triggers listening for event id
// (rearming expired ones, firing delayed consequences).
static inline void run_mission_triggers(int event)
{
    Mission_template &mt = mission_templates[cur_mission->mission_template_no];
    for (int i = 0; i < mt.num_triggers; i++)
    {
        Mission_trigger &t = mt.triggers[i];
        if (t.status == 2)
        {
            if (trigger_elapsed(t.rearm_timer_type, t.rearm_msec) >= t.rearm_interval)
            {
                t.status = 0;
                t.check_msec = rgl_cur_msec[t.check_timer_type];
            }
            else
                continue;
        }
        if (t.status == 0)
        {
            float v = t.check_interval;
            if (!(-0.1f >= v))
                continue;
            float f = floorf(v);
            int i = (int)f;
            int id = i + 1;
            if (v - f <= 0.5f)
                id = i;
            if (id != event)
                continue;
            if (t.conditions.run(id))
            {
                t.status = 2;
                t.rearm_msec = rgl_cur_msec[t.rearm_timer_type];
                t.consequences.run(id);
                continue;
            }
        }
        if (t.status == 1 && trigger_elapsed(t.delay_timer_type, t.delay_msec) >= t.delay)
        {
            t.status = 2;
            t.rearm_msec = rgl_cur_msec[t.rearm_timer_type];
            t.consequences.run(event);
        }
    }
}

// WBRE_EQUIV _ZN5Agent11issue_orderEi: trigger loop block layout and register allocation differ
// Gives an order to the agent's selected groups and fires the mission
// template's ti_on_order_issued triggers.
// Finds the ammunition for the weapon in slot (default: the right hand) among
// the four weapon slots: returns the first matching stack (or one still
// holding ammo if none counted so far has any), its slot in ammo_slot, and the
// total ammo left and capacity. Without a match, the weapon's default ammo.
// WBRE_EQUIV _ZNK5Agent13get_ammo_infoEiRiS0_S0_: code layout differs; on the no-weapon early return the uninitialised cur_ammo half of the result is a stale register in the target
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

// WBRE_WIP _ZN5Agent19set_position_clientERK7rglVec3: equivalent, but equiv.py passes the by-value rglVec3 in a GPR and so compares the unused rcx as the bool arg
struct hkVector4f
{
    float v[4];
    char extra;
};
hkVector4f get_hk_vec(const rglVec3 &v);

class hkTransformf;

class hkpShapePhantom
{
  public:
    void setTransform(const hkTransformf &transform);
};

class hkpCharacterProxy
{
  public:
    hkpShapePhantom *getShapePhantom();
    void setPosition(const hkVector4f &pos);
};

class hkpKeyframedRigidMotion
{
  public:
    void applyForce(float dt, const hkVector4f &force);
};

// WBRE_EQUIV _ZN5Agent27ragdoll_recursive_add_forceERK7rglVec3RKiS4_: identical force propagation, clamp and random recursion; GCC register allocation, temp stack slots, dt clamp (maxss vs select) and loop layout differ
void Agent::ragdoll_recursive_add_force(const rglVec3 &force, const int &bone, const int &prev)
{
    rglSkeleton *skeleton = input->skeleton;
    rglBone &b = skeleton->bones[bone];
    if (b.entity)
    {
        float scale = skeleton->model->bones[bone].field_128 * 0.5f;
        if (scale < 10.0f)
        {
            if (scale < 1.0f)
                scale = 1.0f;
        }
        else
            scale = 10.0f;
        rglVec3 f = force * scale;
        f.w = 0;
        hkVector4f hk = {};
        hk = get_hk_vec(f);
        float dt = 0.025f;
        if (!(dt > rgl_dt[2]))
            dt = rgl_dt[2];
        b.entity->activate();
        ((hkpKeyframedRigidMotion *)((char *)b.entity + 0x150))->applyForce(dt, hk);
    }
    for (int i = 0; i < b.num_children; i++)
    {
        int &child = b.children[i];
        float scale = (float)(vc_rand() % 15817) / 15817.0f * 0.3f + 0.4f;
        rglVec3 f = force * scale;
        f.w = 0;
        if (child != bone)
            ragdoll_recursive_add_force(f, child, bone);
    }
}

// WBRE_EQUIV _ZN5Agent22copy_params_from_horseEv: identical copies and physics update; GCC schedules the independent field_64/facing/face_angle copies in a different order
void Agent::copy_params_from_horse()
{
    Agent &horse = cur_mission->agents[horse_agent_no];
    position = horse.position;
    position_offset[0] = horse.position_offset[0];
    position_offset[1] = horse.position_offset[1];
    position_offset[2] = horse.position_offset[2];
    position_correction = horse.position_correction;
    facing = horse.facing;
    face_angle = horse.face_angle;
    field_64 = horse.field_64;
    face_heading = horse.face_heading;
    field_2a0 = horse.field_2a0;
    field_9220 = horse.field_9220;
    pos_vel = horse.pos_vel;
    ground_quad = horse.ground_quad;
    *(rglVec2 *)&kick_vel_x = *(const rglVec2 *)&horse.kick_vel_x;
    *(int *)&integrate_flag = *(const int *)&horse.integrate_flag;
    position_delta = horse.position_delta;
    if (physics_entity)
    {
        hkVector4f p = get_hk_vec(horse.position);
        p.v[2] += 2.6f;
        hkpShapePhantom *horse_phantom = ((hkpCharacterProxy *)horse.physics_entity)->getShapePhantom();
        hkpShapePhantom *phantom = ((hkpCharacterProxy *)physics_entity)->getShapePhantom();
        phantom->setTransform(*(hkTransformf *)((char *)horse_phantom + 0xf0));
        ((hkpCharacterProxy *)physics_entity)->setPosition(p);
    }
}

void Agent::set_position_client(const rglVec3 &pos)
{
    if ((no == cur_mission->player_agent_no ||
         (cur_mission->player_agent_no == rider_agent_no && rider_agent_no >= 0)) &&
        cur_mission->m_59cf8)
        return;
    rglVec3 p;
    p.x = pos.x + position_offset[0] * 20.0f;
    p.y = pos.y + position_offset[1] * 20.0f;
    p.z = pos.z + position_offset[2] * 20.0f;
    p.w = 0;
    rglVec3 old = position;
    position = p;
    position_correction.z += old.z - p.z;
    position_correction.y += old.y - p.y;
    position_correction.x += old.x - p.x;
    if (physics_entity && rgl_physics_manager.f_30)
        rgl_physics_manager.set_character_position((hkpCharacterProxy *)physics_entity, p, true);
    if (type == 1 && cur_mission->agents.is_valid(rider_agent_no))
    {
        Agent &rider = cur_mission->agents[rider_agent_no];
        rider.position_correction.x = 0;
        rider.position_correction.y = 0;
        rider.position_correction.z = 0;
        rider.position = position;
        cur_mission->agents[rider_agent_no].field_64 = 0;
    }
    client_position = p;
    client_position_msec = rgl_cur_msec[client_timer_type];
}

void Agent::issue_order(int order)
{
    cur_mission->issue_order_to_group(no, order);
    basic_game.trigger_params[0] = order;
    basic_game.trigger_params[1] = no;
    run_mission_triggers(-71);
}

// Knocks the agent down (or plays its struck animation when mounted),
// fires the mission template's ti_on_agent_knocked_down triggers and
// restores its hit points.
// WBRE_WIP _ZN5Agent19become_knocked_downERKi: register allocation and block layout differ [demoted seed=0x90e9df4b4597572a: run #43 (m4:0x4026ca58=1): stop mismatch: target=pages vs ours=steps]
void Agent::become_knocked_down(const int &killer_agent_no)
{
    if (type == 0)
    {
        if (alt_crossbow_stance)
            alt_crossbow_stance = false;
        if (horse_agent_no == -1)
        {
            int channel = 0;
            int action = 0x1b8;
            set_action_channel(channel, action);
            action = 0x1b9;
            channel = 1;
            set_action_channel(channel, action);
            integrate_flag &= ~1;
            field_150 = -1;
            integrate_msec = rgl_cur_msec[integrate_timer_type] + 60000;
            vel.z += facing.z * -0.6f;
            vel.y += facing.y * -0.6f;
            vel.x += facing.x * -0.6f;
        }
        else
        {
            int action = get_striked_action(0);
            int channel = 1;
            set_action_channel(channel, action);
        }
        basic_game.trigger_params[0] = no;
        basic_game.trigger_params[1] = killer_agent_no;
        basic_game.trigger_params[2] = 0;
        run_mission_triggers(-27);
    }
    hit_points_f = hit_points_base;
    hit_points_i = (int)ceilf(hit_points_base);
}

// Switches the item slot held in a hand, firing the mission template's
// ti_on_item_unwielded / ti_on_item_wielded triggers.
// WBRE_EQUIV _ZN5Agent16set_wielded_itemERKiS1_: register allocation and block layout differ
void Agent::set_wielded_item(const int &hand, const int &slot)
{
    int old = wielded[hand];
    if (old == slot)
        return;
    if (old >= 0 && item_slot[old].item_id >= 0)
    {
        basic_game.trigger_params[1] = item_slot[old].item_id;
        basic_game.trigger_params[0] = no;
        run_mission_triggers(-58);
    }
    wielded[hand] = slot;
    int cur = wielded[hand];
    if (cur >= 0 && item_slot[cur].item_id >= 0)
    {
        basic_game.trigger_params[1] = item_slot[cur].item_id;
        basic_game.trigger_params[0] = no;
        run_mission_triggers(-57);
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

// Base durations of AI states 4..14 (others last 5).
static const float ai_state_durations[11] = {8.0f, 10.0f, 10.0f, 9.0f,  2.0f, 5.0f,
                                             5.0f, 10.0f, 5.0f,  10.0f, 10.0f};

// Whether an AI state is one of the ranged (4, 7, 8) or melee (5, 6) ones.
static inline bool ai_state_is_ranged(unsigned s)
{
    return s < 9 && ((1u << s) & 0x190);
}

static inline bool ai_state_is_melee(unsigned s)
{
    return s < 9 && ((1u << s) & 0x60);
}

// WBRE_EQUIV _ZN5Agent8set_aisbEi: state-kind tests are laid out differently
// Enters an AI state, reselecting the weapon mode when the state's kind
// changes, and draws its duration (+-25%).
void Agent::set_aisb(int state)
{
    int old = ai_state;
    ai_state = state;
    if (ai_state_is_ranged(old) != ai_state_is_ranged(state) ||
        ai_state_is_melee(old) != ai_state_is_melee(state) || weapon_mode_dirty)
    {
        weapon_mode_dirty = false;
        auto_select_weapon_mode();
        state = ai_state;
    }
    float duration = 5.0f;
    if ((unsigned)(state - 4) < 11)
        duration = ai_state_durations[state - 4];
    ai_state_timer = ((float)(vc_rand() % 15817) / 15817.0f * 0.5f + 0.75f) * duration;
}

// WBRE_EQUIV _ZN5Agent26set_foot_action_for_clientEv: body-frame product scheduling and branch layout differ
// Picks the foot (walk or ride) animation of an agent driven by the
// network: the local player's agent uses its own movement input, others
// their reported velocity in the body frame.
void Agent::set_foot_action_for_client()
{
    if (type != 0)
        return;
    if (horse_agent_no != -1)
    {
        set_human_ride_animation();
        return;
    }
    if (no == cur_mission->player_agent_no)
    {
        set_human_walk_animation((const rglVec2 &)kick_vel_x, walk_anim_speed);
        return;
    }
    const rglVec3 &v = client_velocity;
    rglVec3 l;
    l.x = v.x * body_dir.x + v.y * body_dir.y + v.z * body_dir.z;
    l.y = v.x * body_fwd.x + v.y * body_fwd.y + v.z * body_fwd.z;
    l.z = v.x * body_up.x + v.y * body_up.y + v.z * body_up.z;
    if (l.x + l.y + l.z < 1000.0f)
        set_human_walk_animation((const rglVec2 &)l, walk_anim_speed);
}

// WBRE_EQUIV _ZN5Agent24set_ai_move_target_pointERK7rglVec3P15rglAI_mesh_face: path-end address lands in rdx instead of rax and the two sqrtf fallback blocks are emitted in the opposite order
// Points the AI at a new move target. Keeps the current path when the face
// changes but the old destination is already close to the new target.
void Agent::set_ai_move_target_point(const rglVec3 &target, rglAI_mesh_face *face)
{
    float end_dist;
    float dist;
    if (num_path_points > 0)
    {
        rglVec3 d = path_points[num_path_points - 1].pos - target;
        end_dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
        rglVec3 e = target - position;
        dist = sqrtf(e.x * e.x + e.y * e.y + e.z * e.z);
    }
    else
    {
        end_dist = 1.0f;
        dist = 0.0f;
    }
    if (get_ai_face() != face)
    {
        if (field_8b58 != 0 && (end_dist < dist * 0.12f || face == move_target_face))
        {
            field_a78 = 0;
            goto keep_path;
        }
        field_a78 = 1;
    }
    field_8b58 = 0;
keep_path:
    follow_agent_no = -1;
    move_target = target;
    move_target_face = face;
    formation_target.x = 0.0f;
    formation_target.y = 0.0f;
    formation_target.z = 0.0f;
    field_8b6c = 1;
    field_8b64 = 0;
}

// WBRE_EQUIV _ZN5Agent24set_ai_move_target_agentEi: register allocation and block order differ
// Sets the AI to go after agent `agent_no`; keeps the current path when the
// target is still near its end or near where the target was when it was
// planned.
void Agent::set_ai_move_target_agent(int agent_no)
{
    float end_dist;
    float dist;
    if (num_path_points > 0)
    {
        const Agent &target = cur_mission->agents[agent_no];
        const rglVec3 &end = path_points[num_path_points - 1].pos;
        float dx = end.x - target.position.x;
        float dy = end.y - target.position.y;
        float dz = end.z - target.position.z;
        end_dist = sqrtf(dx * dx + dy * dy + dz * dz);
        float ex = target.position.x - position.x;
        float ey = target.position.y - position.y;
        float ez = target.position.z - position.z;
        dist = sqrtf(ex * ex + ey * ey + ez * ez);
    }
    else
    {
        end_dist = 1.0f;
        dist = 0.0f;
    }
    if (get_ai_face() != cur_mission->agents[agent_no].get_ai_face())
    {
        if (field_8b58 != 0)
        {
            if (end_dist < dist * 0.12f)
            {
                field_a78 = 0;
                goto keep_path;
            }
            rglVec3 p = cur_mission->agents[agent_no].position - pre_target_agent_position.pos;
            float moved = sqrtf(p.x * p.x + p.y * p.y + p.z * p.z);
            if (moved < dist * 0.12f || cur_mission->agents[agent_no].get_ai_face() == move_target_face)
            {
                field_a78 = 0;
                goto keep_path;
            }
        }
        field_a78 = 1;
    }
    field_8b58 = 0;
keep_path:
    follow_agent_no = agent_no;
    Agent &target = cur_mission->agents[agent_no];
    move_target = target.position;
    formation_target = target.field_9220;
    move_target_face = target.get_ai_face();
    field_8b6c = 2;
    field_8b64 = 0;
}

extern int rgl_HLSL_mode;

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

// WBRE_EQUIV _ZN5Agent33set_item_alternative_usage_clientERKiS1_: register allocation and block order differ
// Network update of a weapon slot's alternative usage; when it changes the
// wielded weapon kind, refreshes meshes and switches the upper-body stance.
void Agent::set_item_alternative_usage_client(const int &slot, const int &value)
{
    int old_item = get_weapon_item(0).item_id;
    alternate_mode[slot] = value;
    if (!input || slot != wielded[0])
        return;
    if (old_item == get_weapon_item(0).item_id)
        return;
    refresh_meshes_and_encumbrance();
    update_weapons();
    int player = cur_mission->player_agent_no;
    if (no == player && player >= 0)
    {
        cur_mission->agents[player].update_weapon_meshes();
        if (cur_game->field_14174)
            cur_mission->agents[cur_mission->player_agent_no].hide_head();
        else
            cur_mission->agents[cur_mission->player_agent_no].show_head();
    }
    int channel;
    int action;
    if (item_kinds[get_weapon_item(0).item_id].properties & 0x200000000000ULL)
    {
        agent_class = 0;
        action = (action_slot[1].action_id & 0xfff) == 0x3c ? -0x3c : -0xc;
        channel = 1;
        set_action_channel(channel, action);
        action = (item_kinds[get_weapon_item(0).item_id].capabilities & 0x7000000000ULL) ? 0x1ee : 0x1d0;
    }
    else
    {
        if (!(item_kinds[old_item].properties & 0x200000000000ULL))
            return;
        agent_class = 0;
        action = (action_slot[1].action_id & 0xfff) == 0x3c ? -0x3c : -0xc;
        channel = 1;
        set_action_channel(channel, action);
        action = (item_kinds[get_weapon_item(0).item_id].capabilities & 0x7000000000ULL) ? 0x1ef : 0x1d1;
    }
    channel = 1;
    set_action_channel(channel, action);
}

// WBRE_EQUIV _ZN5Agent18set_item_flags_auxERKiS1_: register allocation and block order differ
// Network update of a slot's item flags (ammo, modifier, shield damage);
// refreshes the quiver and the meshes when what they show changed.
void Agent::set_item_flags_aux(const int &slot, const int &flags)
{
    Item &item = item_slot[slot];
    if (item.item_id < 0)
    {
        item.cur_ammo = flags;
        return;
    }
    Item old = item;
    int type = item.type();
    if ((type == 10 || type == 18 || type - 5U <= 1) && entity_ptrs[slot + 17])
    {
        int old_left = old.max_ammo() - old.b0;
        item.cur_ammo = flags;
        if (item.max_ammo() - item.b0 != old_left)
            update_quiver_meshes();
    }
    item.cur_ammo = flags;
    int modifier = item.item_id >= 0 ? item.kind : 0;
    if (old.kind != modifier || (item_kinds[item.item_id].properties & 0xff) == 7 &&
                                    ((short)old.cur_ammo == 0) != ((short)item.cur_ammo == 0))
    {
        if (this->type != 0)
            return;
        refresh_meshes_and_encumbrance();
        int player = cur_mission->player_agent_no;
        if (no == player && player >= 0)
        {
            cur_mission->agents[player].update_weapon_meshes();
            if (cur_game->field_14174)
                cur_mission->agents[cur_mission->player_agent_no].hide_head();
            else
                cur_mission->agents[cur_mission->player_agent_no].show_head();
        }
    }
}

// WBRE_EQUIV _ZNK5Agent16get_body_capsuleER10rglCapsule: register allocation and block layout differ
// Fills the body capsule in world space: humans span from between the spine
// bones to the head bone of the posed skeleton (or a fixed upright capsule,
// with a warning, when there is no entity), horses lie along their back.
void Agent::get_body_capsule(rglCapsule &cap) const
{
    rglVec3 a, b;
    float r;
    if (type == 0)
    {
        if (input == 0)
        {
            rgl_window_manager.post_message_line(rglString("WARNING:CHECK INVALID ENTITY"), -1, false);
            rglVec3 up, half;
            up.x = 0.0f;
            up.y = 0.0f;
            up.z = horse_agent_no == -1 ? 0.8f : 1.5f;
            half.x = 0.0f;
            half.y = 0.0f;
            half.z = 0.5f;
            rglVec3 c = position + up;
            a = c - half;
            b = c + half;
            r = 0.4f;
        }
        else
        {
            rglBone *bones = input->skeleton->bones;
            a = (frame.transform_to_parent(bones[6].frame.o) + frame.transform_to_parent(bones[3].frame.o)) *
                0.5f;
            b = frame.transform_to_parent(bones[9].frame.o);
            r = height_scale * 0.38f;
        }
    }
    else
    {
        rglVec3 lo, hi;
        lo.x = 0.0f;
        lo.y = -0.3f;
        lo.z = 0.8f;
        hi.x = 0.0f;
        hi.y = 0.8f;
        hi.z = 0.85f;
        a = position + lo;
        b = position + hi;
        r = 0.6f;
    }
    cap.radius = r;
    cap.local_a = a;
    cap.local_b = b;
    cap.refresh_min_max();
}

// WBRE_EQUIV _ZN5Agent24get_quick_body_obj_spaceER10rglCapsule: register allocation and block layout differ
// Fills the quick collision capsule in the agent's object space: the torso for
// humans (between the spine and head bones when the skeleton is posed), the
// barrel for horses. A capsule that should not collide is parked far below.
void Agent::get_quick_body_obj_space(rglCapsule &cap)
{
    rglVec3 a, b;
    float r;
    float s = height_scale;
    if (type == 0)
    {
        rglVec3 base, delta, lo, hi;
        base.x = 0.0f;
        base.y = 0.0f;
        base.z = horse_agent_no == -1 ? 0.95f : 1.5f;
        delta.x = position_delta.x;
        delta.y = position_delta.y;
        delta.z = position_delta.z;
        rglVec3 p = base * s - delta;
        lo.x = 0.0f;
        lo.y = 0.0f;
        lo.z = -0.2f;
        hi.x = 0.0f;
        hi.y = 0.0f;
        hi.z = 0.5f;
        a = p + lo * s;
        b = p + hi * s;
        if (input != 0 && (action_slot[0].action_id & 0x800000))
        {
            rglBone *bones = input->skeleton->bones;
            a = (bones[2].frame.o + bones[5].frame.o) * 0.5f;
            b = bones[9].frame.o;
        }
        r = field_92e8 ? 0.25f : 0.37f;
        if (field_9384 != 2)
        {
            r = 0.0f;
            a.z = -1000.0f;
            b.z = -1000.1f;
        }
    }
    else
    {
        rglVec3 lo, hi;
        lo.x = 0.0f;
        lo.y = -0.3f;
        lo.z = 1.05f;
        hi.x = 0.0f;
        hi.y = 0.67f;
        hi.z = 1.15f;
        a = lo * s;
        b = hi * s;
        r = field_92e8 ? 0.25f : 0.4f;
        if (type == 1 && status != 1)
        {
            r = 0.0f;
            a.z = -1000.0f;
            b.z = -1000.1f;
        }
    }
    cap.radius = r;
    cap.world_a = a;
    cap.world_b = b;
    cap.refresh_min_max();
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

// WBRE_EQUIV _ZN5Agent15set_item_id_auxERKiS1_: register allocation and cmp operand order differ
// Puts item_id into an equipment slot, dropping it from the hand that
// wielded the slot, and refreshes meshes, weapons and the player's view.
void Agent::set_item_id_aux(const int &slot, const int &item_id)
{
    if (item_slot[slot].item_id == item_id)
        return;
    item_slot[slot].item_id = item_id;
    if (item_id == -1)
    {
        if (slot == wielded[0])
        {
            int hand = 0;
            int none = -1;
            set_wielded_item(hand, none);
        }
        else if (slot == wielded[1])
        {
            int hand = 1;
            int none = -1;
            set_wielded_item(hand, none);
        }
    }
    if (!input)
    {
        if (type == 0 && item_slot[slot].item_id == -1 && entity_ptrs[slot + 9])
            *(int *)((char *)entity_ptrs[slot + 9] + 0x108) = 0;
        return;
    }
    if (type != 0)
        return;
    if (slot == wielded[0])
        wielded_mesh_slot[0] = -1;
    if (wielded[1] == slot)
        wielded_mesh_slot[1] = -1;
    refresh_meshes_and_encumbrance();
    update_weapons();
    Mission *m = cur_mission;
    if (no == m->player_agent_no && m->player_agent_no >= 0)
    {
        m->agents[m->player_agent_no].update_weapon_meshes();
        if (cur_game->field_14174 != 0)
            m->agents[m->player_agent_no].hide_head();
        else
            m->agents[m->player_agent_no].show_head();
    }
}

// One physics step: gravity (unless a pending integrate is due), velocity
// integration, Havok dynamics, then the velocity is cleared.
void Agent::do_single_step_move(const float &dt, const bool &flag)
{
    if (!(integrate_flag & 1) ||
        !((float)(long long)(rgl_cur_msec[integrate_timer_type] - integrate_msec) / 100000.0f >= 0.0f))
        vel.z -= 9.8f * dt;
    integrate_velocity(dt);
    do_dynamics_havok(dt, flag);
    vel.x = 0.0f;
    vel.y = 0.0f;
    vel.z = 0.0f;
    readjust_position_delta(dt);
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

// Decays the look turning rate and picks the standing action for the
// current hand mode (crossbow stance and couched lance variants), playing it
// on the upper-body channel while a lower-body action is still running.
// WBRE_EQUIV _ZN5Agent16set_stand_actionEv: block layout and register allocation differ
void Agent::set_stand_action()
{
    int mode = get_hand_mode();
    float old = look_yaw_extra;
    float now = (float)(long long)rgl_cur_msec[2] / 100000.0f;
    float elapsed = now - look_turn_time;
    look_turn_time = now;
    float decay = (0.5f - elapsed) * 2.0f;
    decay = decay < 0.0f ? 0.0f : decay;
    look_turn_rate = decay * look_turn_rate + fabsf(old - look_yaw_extra) * rgl_dt[2];
    look_turn_rate = look_turn_rate > 1.0f ? 1.0f : look_turn_rate;
    if ((action_slot[0].action_id & 0xfff) || horse_agent_no != -1 || type != 0)
        return;
    int action;
    if (mode == 2)
    {
        if (get_weapon_item(0).item_id >= 0 &&
            (item_kinds[get_weapon_item(0).item_id].properties & 0xff) == 9)
            action = alt_crossbow_stance ? 0x1d6 : 0xb;
        else if (!alt_crossbow_stance)
            action = 0xa;
        else
        {
            action = 0x1d5;
            if (get_weapon_item(0).item_id >= 0 &&
                (item_kinds[get_weapon_item(0).item_id].properties & 0x2000000000000ull))
            {
                float limit = 0.01f > module_ini_options.field_1e4 ? 0.01f : module_ini_options.field_1e4;
                if (limit > look_turn_rate)
                    action = 0x1dc;
            }
        }
    }
    else if (mode == 3)
        action = alt_crossbow_stance ? 0x1d4 : 9;
    else if (mode == 1)
        action = alt_crossbow_stance ? 0x1d3 : 8;
    else if (!(alarm_flags & 1) &&
             (no != cur_mission->player_agent_no ||
              (!(mission_templates[cur_mission->mission_template_no].flags & 2) &&
               !(cur_mission->field_d77c & 1))) &&
             basic_game.mode == 0)
        action = stand_action;
    else
        action = alt_crossbow_stance ? 0x1d2 : 7;
    int channel =
        alt_crossbow_stance || (action_slot[0].state == 0x7c && 0.99f > action_slot[0].progress) ? 1 : 0;
    set_action_channel(channel, action);
}

// Entry of the mission's agent grid cell lists.
struct Agent_grid_node
{
    Agent_grid_node *next; // 0x00
    Agent *agent;          // 0x08
};

// Agent grid cell coordinate (wrapped by mask) of a world coordinate.
static inline int agent_grid_cell(float v, float cell_size, unsigned int mask)
{
    float f = v / cell_size;
    if (!(f > 0.0f))
        f -= 0.9999999f;
    return (int)f & mask;
}

// A sideways swing (left or right only) that would hit a friendly human
// standing within weapon reach on that side is turned into an overhead swing
// (or a thrust when overheads aren't possible).
// WBRE_EQUIV _ZN5Agent36fix_movement_flags_for_allies_nearbyEv: register allocation and block layout differ
void Agent::fix_movement_flags_for_allies_nearby()
{
    unsigned int high = agent_flags >> 32;
    if (!(high & 0x600))
        return;
    int weapon = get_weapon_item(0).item_id;
    if (weapon < 0)
        return;
    float rx = facing.y;
    float ry = -facing.x;
    float len = sqrtf(rx * rx + ry * ry + 0.0f);
    float sx = 0.0f;
    float sy = 1.0f;
    if (len > 1e-10f)
    {
        float inv = 1.0f / len;
        sx = rx * inv;
        sy = inv * ry;
    }
    float reach = (float)item_kinds[weapon].missile_len * 0.01f;
    float reach2 = reach * reach;
    float px;
    float py;
    if (high == 0x200)
    {
        float d = reach + 0.4f;
        px = position.x - sx * d;
        py = position.y - d * sy;
    }
    else
    {
        float d = reach + 0.4f;
        px = position.x + sx * d;
        py = position.y + d * sy;
    }
    Mission *m = cur_mission;
    float cell = m->agent_grid_cell_size;
    unsigned int mask_x = m->agent_grid_mask_x;
    unsigned int mask_y = m->agent_grid_mask_y;
    int y0 = agent_grid_cell(py - 1.0f, cell, mask_y);
    int x0 = agent_grid_cell(px - 1.0f, cell, mask_x);
    int y1 = agent_grid_cell(py + 1.0f, cell, mask_y);
    int x1 = agent_grid_cell(px + 1.0f, cell, mask_x);
    Agent_grid_node ***grid = m->agent_grid;
    int x = x0;
    int y = y0;
    for (;;)
    {
        for (Agent_grid_node *n = grid[x][y]; n; n = n->next)
        {
            Agent *other = n->agent;
            if (other == this || other->type != 0 || !is_friend(*other))
                continue;
            float dy = other->position.y - py;
            float dx = other->position.x - px;
            if (!(dy * dy + dx * dx < reach2))
                continue;
            agent_flags = (agent_flags & 0xffffffffull) | ((unsigned long long)(high & ~0x1e00u) << 32);
            if (check_attack_dir_validity(0, 3))
                agent_flags |= 0x80000000000ull;
            else if (check_attack_dir_validity(0, 0))
                agent_flags |= 0x100000000000ull;
            return;
        }
        if (x == x1)
        {
            if (y == y1)
                return;
            y = (y + 1) & mask_y;
            x = x0;
        }
        else
            x = (x + 1) & mask_x;
    }
}

// WBRE_WIP _ZN5Agent24add_blood_to_body_meshesERK7rglVec3f: loop shapes and frame-copy placement differ from the original [demoted seed=0x2a4fdfc9eebb396c: run #47: spray_color_mesh size 1-ULP float diff (0.49f)]
// Paints blood onto the meshes of the agent's skeleton near `pos`.
void Agent::add_blood_to_body_meshes(const rglVec3 &pos, float amount)
{
    float size = amount * amount * 0.036f;
    if (size < 0.0f)
        size = 0.0f;
    else if (size >= 0.49f)
        size = 0.49f;
    float strength = amount * 0.07f;
    if (strength < 0.0f)
        strength = 0.0f;
    else if (strength >= 1.0f)
        strength = 1.0f;
    rglVec3 color = {0.4f, 0.01f, 0.01f, 1.0f};
    if (!input)
        return;
    rglSkeleton *skel = input->skeleton;
    rglMeta_mesh *meta_meshes[33];
    int n = 0;
    for (size_t i = 0; i < skel->meta_meshes.size(); i++)
        if (n < 32)
            meta_meshes[n++] = skel->meta_meshes[i];
    for (int b = 0; b < skel->num_bones; b++)
    {
        std::vector<rglMeta_mesh *> &v = skel->bones[b].meta_meshes;
        for (size_t i = 0; i < v.size(); i++)
            if (n < 32)
                meta_meshes[n++] = v[i];
    }
    for (int i = 0; i < n; i++)
    {
        rglMeta_mesh *mm = meta_meshes[i];
        if (!mm || !mm->visibility_mask)
            continue;
        int cur = mm->cur_lod;
        if (cur >= mm->num_lods)
            continue;
        for (int j = 0; j < mm->num_lods; j++)
        {
            for (unsigned k = 0; k < mm->lods[j].meshes.size(); k++)
            {
                rglMesh *mesh = mm->lods[j].meshes[k];
                if (!mesh)
                    continue;
                rglMatrix_frame frame = input->frame;
                if (cur == j)
                    frame = mm->lods[cur].meshes[k]->f_2fc;
                else if (mm->lods[cur].meshes.size() != 0)
                    frame = mm->lods[cur].meshes[0]->f_2fc;
                spray_color_mesh(mesh, frame, pos, size, strength, color);
            }
        }
    }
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

// The AI-mesh face under the agent, looked up again once the agent has moved:
// first the face itself, then its neighbours, then the whole mesh.
// WBRE_EQUIV _ZN5Agent11get_ai_faceEv: the neighbour search block layout and register use differ from the original
rglAI_mesh_face *Agent::get_ai_face()
{
    rglAI_mesh_face *face = ai_face;
    if (face && !face->f_a4)
        ai_face = face = 0;
    float dy = ai_face_pos.y - position.y;
    float dx = ai_face_pos.x - position.x;
    float dz = ai_face_pos.z - position.z;
    if (!(dz * dz + dy * dy + dx * dx > 1e-13f))
        return face;
    ai_face_pos = position;
    if (!face)
    {
        ai_face = cur_mission->scene->get_nearest_ai_mesh_face_for_position(position);
        return ai_face;
    }
    int n = face->vertex_count;
    int i;
    for (i = 0; i < n; i++)
    {
        rglAI_mesh_vertex *a = face->vertices[i];
        rglAI_mesh_vertex *b = face->vertices[(i + 1) % n];
        if ((b->f_8 - a->f_8) * (position.y - a->f_c) - (b->f_c - a->f_c) * (position.x - a->f_8) < 0.0f)
            break;
    }
    if (i >= n)
        return face;
    rglAI_mesh_face *found = cur_mission->scene->get_neighbour_ai_mesh_face_for_position(position, face);
    ai_face = found;
    if (!found)
        ai_face = found = cur_mission->scene->get_nearest_ai_mesh_face_for_position(position);
    if (field_8b58 && found && face != found)
    {
        // Moving to a face that shares no vertex with the old one.
        bool shared = false;
        for (int j = 0; j < face->vertex_count && !shared; j++)
            for (int k = 0; k < found->vertex_count; k++)
                if (found->vertices[k] == face->vertices[j])
                {
                    shared = true;
                    break;
                }
        if (!shared)
        {
            field_a78 = 1;
            field_8b58 = 0;
        }
    }
    return found;
}

// Deletes every mesh and meta mesh attached to the agent's skeleton (per bone
// and on the skeleton itself) and forgets the item entities.
// WBRE_EQUIV _ZN5Agent12clear_meshesEv: same loops and deletes; the inlined ~rglMeta_mesh allocates registers and spills the bone index differently
void Agent::clear_meshes()
{
    rglSkeleton *skel = input->skeleton;
    for (int i = 0; i < skel->num_bones; i++)
    {
        std::vector<rglMesh *> &v = skel->bones[i].meshes_1f0;
        for (std::vector<rglMesh *>::iterator it = v.begin(); it != v.end(); ++it)
            if (*it)
                delete *it;
        v.resize(0);
    }
    for (std::vector<rglMesh *>::iterator it = skel->meshes.begin(); it < skel->meshes.end(); ++it)
        if (*it)
            delete *it;
    skel->meshes.resize(0);
    for (int i = 0; i < skel->num_bones; i++)
    {
        std::vector<rglMeta_mesh *> &v = skel->bones[i].meta_meshes;
        for (std::vector<rglMeta_mesh *>::iterator it = v.begin(); it < v.end(); ++it)
            if (*it)
                delete *it;
        v.resize(0);
    }
    for (std::vector<rglMeta_mesh *>::iterator it = skel->meta_meshes.begin(); it < skel->meta_meshes.end();
         ++it)
        if (*it)
            delete *it;
    skel->meta_meshes.resize(0);
    for (int i = 0; i < 28; i++)
        entity_ptrs[i] = 0;
}

// Result of rgl_intersect_bodies.
class rglIntersection
{
  public:
    rglVec3 normal; // 0x00
    char pad_10[0x30 - 0x10];
};

int rgl_intersect_bodies(rglBody_part const *a, rglBody_part const *b, int count, rglIntersection *out);
void world_raycast_closest(const rglVec3 &from, const rglVec3 &to, rglBody_part **part, rglEntity **entity);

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

// WBRE_EQUIV _ZN5Agent18get_horse_to_mountEv: same search and scoring; register allocation and loop layout differ from the original
// The free, living horse the agent is facing most and can ride (riding
// skill at least the horse's difficulty), weighted by closeness; -1 if no
// horse scores above 0.5.
int Agent::get_horse_to_mount()
{
    int best_no = -1;
    float best = 0.0f;
    Mission *m = cur_mission;
    int i = 0;
    while (i < m->agents.num && !m->agents[i].valid)
        i++;
    if (i >= m->agents.num)
        return -1;
    for (; i < cur_mission->agents.num;)
    {
        Agent &horse = cur_mission->agents[i];
        if (horse.type == 1 && horse.rider_agent_no == -1 && horse.status == 1 && horse.field_9384 == 2)
        {
            int difficulty = horse.item.get_difficulty();
            if (cur_game->troop_get_skill_level(troop_no, 0x18, true) >= difficulty)
            {
                float dx = horse.position.x - position.x;
                float dy = horse.position.y - position.y;
                float dz = horse.position.z - position.z;
                float len = sqrtf(dx * dx + dy * dy + dz * dz);
                if (len > 1e-10f)
                {
                    dx *= 1.0f / len;
                    dy *= 1.0f / len;
                }
                else
                {
                    dx = 0.0f;
                    dy = 1.0f;
                }
                float closeness = 1.0f;
                if (len >= 1.0f)
                    closeness = 1.0f / len;
                float facing = dx * look_dir.x + dy * look_dir.y + 1.0f;
                float score = facing * facing * closeness;
                if (score > best)
                {
                    best = score;
                    best_no = i;
                }
            }
        }
        i++;
        while (i < cur_mission->agents.num && !cur_mission->agents[i].valid)
            i++;
    }
    if (best <= 0.5f)
        best_no = -1;
    return best_no;
}
