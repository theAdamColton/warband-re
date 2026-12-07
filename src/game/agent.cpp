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
#include "../../include/network_random_synch.h"
#include "../../include/rgl_random.h"
#include "../rgl/rgl_capsule.h"
#include "../rgl/rgl_entity.h"
#include "../rgl/rgl_particle_system_manager.h"
#include "../rgl/rgl_physics_manager.h"
#include "../rgl/rgl_scene.h"
#include "../../include/rgl_sound_manager.h"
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
    char pad_0[0xb0];
    float blood_burst_size; // 0xb0 scales the size of a blood burst
    char pad_b4[0x130 - 0xb4];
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
    char pad_4[0xf38c - 4];
    int team; // 0xf38c team the player joined
    char pad_f390[0xf512 - 0xf390];
    short score; // 0xf512
    char pad_f514[0xf550 - 0xf514];
    Network_random_synch random_synch; // 0xf550 per-player random-value synchroniser
    char pad_f558[0x103c8 - 0xf558];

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
    int get_player_with_agent_id(const int &agent_id);

    char pad_0[0xf0];
    int selected_player_no; // 0xf0 -1 = none
    int active_players;     // 0xf4
    int connected_players;  // 0xf8
    char pad_fc[0x158 - 0xfc];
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

void Agent::change_attack_dir_on_chamber_block() {}

void Agent::setup_action_channels() {}

void Agent::refresh_label() {}

// WBRE_EQUIV _ZN5Agent30refresh_meshes_and_encumbranceEv: fails fuzz --runs 1500 --seed 0x9e3779b97f4a7c15 (run #984): stop mismatch: target=steps vs ours=pages; was EQUIV: identical equipment calls, deform-frame min-clamp and weapon colour reset; GCC lays out the two meta-mesh loops and reloads rgl_HLSL_mode instead of keeping it in edi (1041 vs 1103 bytes)
// Rebuilds the agent's scene entity for its current equipment and updates the
// carried weight. The banner and held-weapon meshes get their deform frame
// (or, without shader LODs, their hidden state) refreshed.
void Agent::refresh_meshes_and_encumbrance()
{
    if (!input)
        return;
    Mission::equip_agent_entity((rglStrategic_entity *)input, type, troop_no, field_2e0, item,
                                (rglMeta_mesh **)entity_ptrs, armor, item_slot, no, player_no);
    Mission::equip_agent_entity_weapons((rglStrategic_entity *)input, type, troop_no,
                                        (rglMeta_mesh **)entity_ptrs, action_flags, item_slot, no);

    rglMeta_mesh *meta = (rglMeta_mesh *)entity_ptrs[22];
    if (meta)
    {
        if (rgl_HLSL_mode != 0)
        {
            int num_lods = meta->num_lods;
            if (num_lods > 0)
            {
                for (int i = 0; i < num_lods; i++)
                {
                    std::vector<rglMesh *> &meshes = meta->lods[i].meshes;
                    for (std::vector<rglMesh *>::iterator it = meshes.begin(); it < meshes.end(); ++it)
                    {
                        rglMesh *mesh = *it;
                        rglMesh *base = mesh->base_mesh;
                        if (!base)
                            continue;
                        rglMesh *root = base;
                        while (!root->has_own_faces)
                            root = root->base_mesh;
                        if (root->deform.count <= 0)
                            continue;
                        float value = (float)root->deform.data[root->deform.count - 1];
                        base->deform_time_b = value < 20.0f ? value : 20.0f;
                    }
                }
            }
        }
        else
        {
            int num_lods = meta->num_lods;
            meta->m_deform_state = 0;
            if (num_lods > 0)
            {
                for (int i = 0; i < num_lods; i++)
                {
                    std::vector<rglMesh *> &meshes = meta->lods[i].meshes;
                    for (std::vector<rglMesh *>::iterator it = meshes.begin(); it < meshes.end(); ++it)
                    {
                        rglMesh *mesh = *it;
                        rglMesh *root = mesh;
                        while (!root->has_own_faces)
                            root = root->base_mesh;
                        if (root->deform.count <= 0)
                            continue;
                        float value = (float)root->deform.data[root->deform.count - 1];
                        mesh->deform_time_b = value < 20.0f ? value : 20.0f;
                    }
                }
            }
        }
    }

    meta = (rglMeta_mesh *)entity_ptrs[23];
    if (meta)
    {
        if (rgl_HLSL_mode != 0)
        {
            int num_lods = meta->num_lods;
            if (num_lods > 0)
            {
                for (int i = 0; i < num_lods; i++)
                {
                    std::vector<rglMesh *> &meshes = meta->lods[i].meshes;
                    for (std::vector<rglMesh *>::iterator it = meshes.begin(); it < meshes.end(); ++it)
                    {
                        rglMesh *mesh = *it;
                        rglMesh *base = mesh->base_mesh;
                        if (!base)
                            continue;
                        rglMesh *root = base;
                        while (!root->has_own_faces)
                            root = root->base_mesh;
                        if (root->deform.count <= 0)
                            continue;
                        float value = (float)root->deform.data[root->deform.count - 1];
                        base->deform_time_b = value < 20.0f ? value : 20.0f;
                    }
                }
            }
        }
        else
        {
            int num_lods = meta->num_lods;
            meta->m_deform_state = 0;
            if (num_lods > 0)
            {
                for (int i = 0; i < num_lods; i++)
                {
                    std::vector<rglMesh *> &meshes = meta->lods[i].meshes;
                    for (std::vector<rglMesh *>::iterator it = meshes.begin(); it < meshes.end(); ++it)
                    {
                        rglMesh *mesh = *it;
                        rglMesh *root = mesh;
                        while (!root->has_own_faces)
                            root = root->base_mesh;
                        if (root->deform.count <= 0)
                            continue;
                        float value = (float)root->deform.data[root->deform.count - 1];
                        mesh->deform_time_b = value < 20.0f ? value : 20.0f;
                    }
                }
            }
        }
    }

    if (rgl_HLSL_mode != 0 && wielded[0] >= 0)
    {
        meta = (rglMeta_mesh *)entity_ptrs[wielded[0] + 9];
        if (meta)
        {
            int num_lods = meta->num_lods;
            if (num_lods > 0)
            {
                for (int i = 0; i < num_lods; i++)
                {
                    rglMesh *mesh = meta->lods[i].meshes[0];
                    mesh->f_174 = 0;
                    mesh->color = 0xffffffff;
                    if ((mesh->material->flags & 0x700) == 0x700)
                        mesh->sorting_key_valid = false;
                }
            }
        }
    }
    equipment_weight = calculate_encumberance();
}

void Agent::set_hit_points(const float &v)
{
    float f = v;
    hit_points_f = f;
    hit_points_i = (int)ceilf(f);
}

// WBRE_EQUIV _ZN5Agent25select_action_alternativeEi: same scoring, weight table and roulette draw; only register allocation / loop forms differ
// Picks one of the action's alternative actions for `hand`: every alternative is scored
// (weapon-specific / mounted bonuses), the best-scoring ones share the probability mass
// and a random draw selects one of them.
int Agent::select_action_alternative(int hand)
{
    float weights[66];

    Action *action = &actions_table->base[action_slot[hand].channel];
    int count = *(int *)(action->data + 0xa0);
    if (count <= 0)
    {
        vc_rand();
        return -1;
    }

    char *alternatives = *(char **)(action->data + 0x98);
    int best = -100;
    for (int i = 0; i < count; ++i)
    {
        int flags = *(int *)(alternatives + i * 0x148 + 0x04);
        int score = 0;
        if (flags & 0x1000000)
            score = (action_flags & 0x4) ? 2 : -10;
        if (flags & 0x2000000)
            score += ((action_flags & 0x8) && horse_agent_no != -1) ? 2 : -10;
        if (score > best)
        {
            for (int j = 0; j < i; ++j)
                weights[j] = 0.0f;
            weights[i] = 1.0f;
            best = score;
        }
        else
            weights[i] = (score == best) ? 1.0f : 0.0f;
    }

    float total = 0.0f;
    for (int i = 0; i < count; ++i)
        total += weights[i];
    float limit = total * ((float)(vc_rand() % 15817) / 15817.0f);

    float cumulative = 0.0f;
    for (int i = 0; i < count; ++i)
    {
        cumulative += weights[i];
        if (cumulative >= limit)
            return i;
    }
    return -1;
}

bool Agent::is_neutral(const Agent &other) const
{
    if (is_enemy(other))
        return false;
    return !is_friend(other);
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

// Runs the mission template's triggers listening for `event`: re-arms expired
// ones, fires the delayed consequences, and arms the condition blocks whose
// interval matches the event (without running their consequences here).
static inline void run_mount_triggers(int event)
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
                continue;
            }
        }
        if (t.status == 1 && trigger_elapsed(t.delay_timer_type, t.delay_msec) >= t.delay)
        {
            t.consequences.run(event);
            t.status = 2;
            t.rearm_msec = rgl_cur_msec[t.rearm_timer_type];
        }
    }
}

// Client side of a mount change: points the agent at its new horse (or clears
// the pointer on dismount), fires the mounted/dismounted triggers, and drops
// the animation state so the riding pose starts fresh.
// WBRE_EQUIV _ZN5Agent25set_horse_agent_id_clientERKiS1_S1_S1_: identical statements, calls and
// memory writes; the target lays the mount-clear and tail blocks out differently (test/js + cmp/jge
// inlined is_valid, shared tail duplicated, opposite branch polarities) and allocates registers
// differently (codegen and block placement only)
void Agent::set_horse_agent_id_client(const int &id, const int &x, const int &y, const int &z)
{
    if (horse_agent_no != id)
    {
        int old = horse_agent_no;
        if (cur_mission->agents.is_valid(old))
            cur_mission->agents[old].agent_flags_hi = 0;
        if (type != 0)
        {
            horse_agent_no = id;
        }
        else
        {
            if (old == -1)
            {
                if (id != -1)
                {
                    basic_game.trigger_params[0] = no;
                    basic_game.trigger_params[1] = id;
                    run_mount_triggers(-55);
                }
            }
            else if (id == -1)
            {
                basic_game.trigger_params[0] = no;
                basic_game.trigger_params[1] = old;
                run_mount_triggers(-56);
            }
            horse_agent_no = id;
            if (no == cur_mission->player_agent_no || player_no == multiplayer_data.selected_player_no)
            {
                cur_mission->m_53bd0 = 0;
                cur_mission->m_53bd4 = 0;
                cur_mission->anim_record_start = 0;
                cur_mission->anim_record_count = 0;
            }
            field_90a0 = 0;
            agent_class = 0;
            if (status == 1)
            {
                set_action_channel(1, -33);
                set_action_channel(0, id == -1 ? 141 : 140);
                body_rotation = 0.0f;
                refresh_label_banner();
            }
        }
    }
    position_offset[0] = x;
    position_offset[1] = y;
    position_offset[2] = z;
}

// WBRE_EQUIV _ZN5Agent11issue_orderEi: trigger loop block layout and register allocation differ
// Gives an order to the agent's selected groups and fires the mission
// template's ti_on_order_issued triggers.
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
// WBRE_EQUIV _ZN5Agent19become_knocked_downERKi: register allocation and block layout differ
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

// WBRE_EQUIV _ZN5Agent12end_rag_dollEb: identical control flow, field offsets, loop structure (incl. the iterator-form meta-mesh deform loop) and calls; only codegen differs: the target keeps `this` in rbx and spills it to the stack (rbx doubles as a loop index) while ours keeps it in r14, and the mode-check block sits inline instead of at the end (557 vs 553 bytes)
// Ends the agent's ragdoll: hands the physics world back, re-deforms the
// skeleton's meshes once the frames are set up again, drops the items the
// agent still holds on the ground and registers the corpse for fading.
void Agent::end_rag_doll(bool flag)
{
    rgl_physics_manager.end_world(field_93f8);
    field_9390 = 0;
    field_93c0 = 0;
    if (status != 1)
    {
        if (type == 0)
            make_hands_parallel_to_ground();
        rglSkeleton *skel = input->skeleton;
        if (skel->field_98 == 0)
        {
            skel->setup_frames();
            for (size_t i = 0; i < skel->meshes.size(); i++)
                skel->deform_mesh(skel->meshes[i], true);
            for (size_t i = 0; i < skel->meta_meshes.size(); i++)
            {
                rglMeta_mesh *mm = skel->meta_meshes[i];
                for (int j = 0; j < mm->num_lods; j++)
                {
                    std::vector<rglMesh *> &meshes = mm->lods[j].meshes;
                    std::vector<rglMesh *>::iterator it = meshes.begin();
                    while (it < meshes.end())
                        skel->deform_mesh(*it++, true);
                }
            }
        }
        skel->field_98 = 1;
        if (basic_game.mode != 1 && (basic_game.mode != 0 || no != cur_mission->player_agent_no))
        {
            rglVec3 o = input->frame.o;
            if (o.x >= -1.0f && o.y >= -1.0f && o.z >= -1.0f)
                leave_items_to_ground();
        }
    }
    if (field_9388 <= flag)
    {
        cur_mission->add_corpse_to_fade(this, true, flag);
        field_9384 = 4;
        field_9388 = 1;
        field_92f8 = rgl_cur_msec[field_92f0];
    }
}

// WBRE_EQUIV _ZN5Agent18create_blood_burstERKf: same guards, same inlined frame orthogonalisation (normalise, cross, normalise, cross), same tag picks and same two bursts; only xmm allocation/scheduling and the clamp's min form differ (1261 vs 1245 bytes)
// Blood spray on a hit: a burst of the skin's two blood particle effects (or the
// particle manager's defaults) fired from the last recorded blow, oriented along
// the blow's direction.
void Agent::create_blood_burst(float const &damage)
{
    if (!(damage > 1.0f)) // a NaN damage also stops here
        return;
    if (cur_mission->field_d77c & 1)
        return;
    if (rgl_config.m_at_0xd4 == 0)
        return;
    float f = (damage + 5.0f) * 0.1f * module_ini_options.blood_burst_size + 1.0f;
    float amount = 1.0f;
    if (!(f < 1.0f))
        amount = (50.0f < f) ? 50.0f : f;

    rglMatrix_frame frame;
    frame.rot_f.x = -last_blow.burst_dir.x;
    frame.rot_f.y = -last_blow.burst_dir.y;
    frame.rot_f.z = 0.5f - last_blow.burst_dir.z;
    frame.rot_u.x = 0.0f;
    frame.rot_u.y = 0.0f;
    frame.rot_u.z = 1.0f;
    frame.o = last_blow.burst_pos;

    float len2 =
        frame.rot_f.x * frame.rot_f.x + frame.rot_f.y * frame.rot_f.y + frame.rot_f.z * frame.rot_f.z;
    float len = sqrtf(len2);
    if (len > 0.0f)
    {
        float inv = 1.0f / len;
        frame.rot_f.x *= inv;
        frame.rot_f.y *= inv;
        frame.rot_f.z *= inv;
    }
    else
    {
        frame.rot_f.x = 0.0f;
        frame.rot_f.y = 1.0f;
        frame.rot_f.z = 0.0f;
    }
    frame.rot_s = cross(frame.rot_f, frame.rot_u);

    len2 = frame.rot_s.x * frame.rot_s.x + frame.rot_s.y * frame.rot_s.y + frame.rot_s.z * frame.rot_s.z;
    len = sqrtf(len2);
    if (len > 0.0f)
    {
        float inv = 1.0f / len;
        frame.rot_s.x *= inv;
        frame.rot_s.y *= inv;
        frame.rot_s.z *= inv;
    }
    else
    {
        frame.rot_s.x = 0.0f;
        frame.rot_s.y = 1.0f;
        frame.rot_s.z = 0.0f;
    }
    frame.rot_u = cross(frame.rot_s, frame.rot_f);

    int tag_1 = 0;
    int tag_2 = 0;
    if (face_gen.num_skins != 0)
    {
        Face_instance &skin = face_gen.skins[0];
        tag_1 = skin.voices[11]; // 0x46c blood-effect tag of the skin
        tag_2 = skin.voices[12]; // 0x470 second blood-effect tag
    }
    if (tag_1 == 0)
        tag_1 = psys_manager.code_map[2]; // psys_game_blood
    if (tag_2 == 0)
        tag_2 = psys_manager.code_map[3]; // psys_game_blood_2

    if (tag_1 >= 0)
    {
        rglParticle_system *ps = cur_mission->add_particle_system_burst(tag_1, frame, (int)(amount + amount));
        if (ps != 0)
        {
            Particle_system_entry &entry = psys_manager.systems[tag_1];
            float speed = (amount + 10.0f) * 0.1f;
            ps->f_0x198 = entry.f_1c0 * speed;
            ps->f_0x19c = entry.f_1c4 * speed;
            ps->f_0x1a0 = entry.f_1c8 * speed;
            ps->f_0x1a4 = 0.0f; // the target's zero-extending store clears it too
            ps->f_0x1ac = entry.f_140 * amount;
        }
    }
    if (tag_2 >= 0)
    {
        rglParticle_system *ps = cur_mission->add_particle_system_burst(tag_2, frame, (int)(amount * 4.0f));
        if (ps != 0)
        {
            Particle_system_entry &entry = psys_manager.systems[tag_2];
            float speed = (amount + 10.0f) * 0.1f;
            ps->f_0x1ac = entry.f_140 * amount;
            ps->f_0x198 = entry.f_1c0 * speed;
            ps->f_0x19c = entry.f_1c4 * speed;
            ps->f_0x1a0 = entry.f_1c8 * speed;
            ps->f_0x1a4 = 0.0f; // the target's zero-extending store clears it too
        }
    }
}

// The default group class of the agent's troop (0 without one).
static int troop_group_class(const Agent *agent)
{
    if (agent->troop_no < 0)
        return 0;
    return cur_game->troop_kinds[agent->troop_no].troop_class;
}

// WBRE_EQUIV _ZNK5Agent21weapon_mode_availableEi: the target clamps the client team and recomputes the group-orders pointer twice (once for the order prelude, once for the loop) and lays out the three mode blocks as separate cold-ish regions, while GCC folds the clamp and pointer into one expression; 851 vs 1212 bytes, identical order checks, damage/thrust/swing tests, slot scan bounds and returns
// Whether the agent's weapons offer the given mode: 1 the melee/ranged switch
// of a weapon, 2 a weapon that still has ammunition, 3 a thrown weapon. A group
// order rules the mode out before the weapons are even looked at, and an order
// for blunt weapons only rules a weapon out when it does enough damage.
bool Agent::weapon_mode_available(int mode) const
{
    int group_class = special_class;
    if (group_class < 0)
        group_class = troop_group_class(this);
    long team = group_no_client;
    if (basic_game.mode != 0)
    {
        if ((unsigned long)team > 0xfa)
            team = 0xfa;
    }
    else if ((unsigned long)team > 7)
        team = 7;
    Group_orders *groups = cur_mission->teams[team].groups;
    if (module_ini_options.use_fire_orders)
    {
        int order = groups[group_class].field_c;
        if (mode == 2)
        {
            if (order != 0)
                return false;
        }
        else if (mode == 1)
        {
            if (order == 1)
                return false;
        }
    }
    else if (mode == 2)
    {
        if (groups[group_class].hold_fire != 0)
            return false;
    }

    int group_order = groups[group_class].field_c;
    const Item *slot = item_slot;
    int count = 1;
    for (;;)
    {
        if (slot->item_id >= 0)
        {
            const Item_kind &kind = item_kinds[slot->item_id];
            unsigned long long flags = kind.properties;
            int type = (unsigned char)flags;
            bool damaging = false;
            if (((kind.thrust_damage >> 8) & 3) != 2 && slot->strike_damage(0) > 1)
                damaging = true;
            else if (((kind.swing_damage >> 8) & 3) != 2 && slot->strike_damage(1) > 1)
                damaging = true;
            if (damaging && group_order == 2)
                goto next_slot;
            if (mode == 1)
            {
                if ((unsigned)(type - 2) <= 2u && (flags & 0x400000))
                    return true;
                if ((flags & 0x20400000) != 0x20400000)
                    goto next_slot;
                if (type != 10)
                    return true;
                int ammo = 0;
                int max_ammo = 0;
                int ammo_slot = 0;
                get_ammo_info(count - 1, ammo, max_ammo, ammo_slot);
                if (count > 3 || ammo > 0)
                    return ammo > 0;
            }
            else if (mode == 2)
            {
                if ((unsigned)(type - 16) > 1u && (unsigned)(type - 8) > 2u)
                    goto next_slot;
                int ammo = 0;
                int max_ammo = 0;
                int ammo_slot = 0;
                get_ammo_info(count - 1, ammo, max_ammo, ammo_slot);
                if (ammo <= 0)
                    goto next_slot;
                if (type != 9 || (flags & 0x100000) == 0 || horse_agent_no == -1)
                    return true;
            }
            else
            {
                bool thrown = mode == 3 && type == 4;
                if (count > 3 || thrown)
                    return thrown;
            }
        }
    next_slot:
        if (count > 3)
            return false;
        slot++;
        count++;
    }
}

// Stops the looping weapon sound and forgets its channel.
static void stop_loop_sound(int &channel)
{
    if (channel < 0)
        return;
    rgl_sound_manager.stop_sound(channel);
    channel = -1;
}

// WBRE_EQUIV _ZN5Agent21handle_combat_actionsERKf: the two action-info helpers are class-static (weak) here so GCC inlines all three call sites instead of emitting calls (the target keeps them out of line)
// Combat actions of one tick: the weapon-mesh/motion-blur reset when an attack
// or defence is being switched to, otherwise (a human with a weapon in hand)
// the melee/ranged attack handling and the defence of the current direction.
void Agent::handle_combat_actions(const float &dt)
{
    if (controller == 2 || (controller != 1 && basic_game.mode != 1))
        check_attack_defense_direction();

    // The parry timer ramps up while defending and drains otherwise.
    if (is_defend_action(action_slot[1].state))
    {
        float v = dt * 3.0f + field_90d8;
        field_90d8 = 1.0f < v ? 1.0f : v;
    }
    else
    {
        float v = field_90d8 - dt * 3.0f;
        field_90d8 = v < 0.0f ? 0.0f : v;
    }

    int which = -1;
    int stage = -1;
    int atk_type = 0;
    int dir = -1;
    if (action_slot[1].state >= 0)
    {
        get_attack_action_info(action_slot[1].state, which, atk_type);
        get_defend_action_info(action_slot[1].state, stage, dir);
    }

    bool switching = (action_slot[0].action_id & 0xfff) > 0x20 && action_slot[0].state >= 0 &&
                     (actions_table->base[action_slot[0].state].data[0xa5] & 4) != 0;
    if (!switching)
        switching = (action_slot[1].action_id & 0xfff) > 0x3f;
    if (!switching && (unsigned)(action_slot[0].state - 0x14) < 5)
        switching =
            which == 1 || (item_slot[wielded[1]].item_id >= 0 && field_a10 == 0 && (dir == 5 || dir == 0));

    if (switching)
    {
        field_90a0 = 0;
        if (rgl_HLSL_mode != 0 && wielded[0] >= 0)
        {
            rglMeta_mesh *mm = (rglMeta_mesh *)entity_ptrs[wielded[0] + 9];
            if (mm != 0 && mm->num_lods != 0)
            {
                rglMesh *mesh = mm->lods[mm->cur_lod].meshes[0];
                mesh->f_174 = 0;
                mesh->color = 0xffffffff;
            }
        }
        if (action_slot[1].state >= 0 && (action_slot[1].action_id & 0xfff) <= 0x3f)
        {
            int w = 0;
            int t = 0;
            get_attack_action_info(action_slot[1].state, w, t);
            if (w == 0 && (unsigned)(action_slot[0].state - 0x14) < 5)
                return;
            int hand = 1;
            int channel = -64;
            set_action_channel(hand, channel);
        }
        agent_class = 0;
        return;
    }

    Item item = get_weapon_item(0);
    if (Agent::type == 0)
    {
        rglSkeleton *sk = input->skeleton;
        if (!sk->frames_valid)
            sk->setup_frames();
        weapon_bone_frame = frame.transform_to_parent(sk->bones[19].frame);
        int id = item.item_id < 0 ? 0 : item.item_id;
        int t = (unsigned char)item_kinds[id].properties;
        if ((unsigned)(t - 2) <= 2 || item.item_id < 0)
        {
            if (basic_game.mode == 1)
            {
                if (cur_mission->player_agent_no == no)
                    handle_combat_actions_melee_client(dt);
            }
            else
                handle_combat_actions_melee(dt);
        }
        else if ((unsigned)(t - 0x10) <= 1 || (unsigned)(t - 8) <= 2)
            handle_combat_actions_ranged(dt);
        if ((unsigned)(t - 8) > 2 && (unsigned)(t - 0x10) > 1)
            stop_loop_sound(loop_sound_channel);
        if (basic_game.mode != 1 || cur_mission->player_agent_no == no)
            handle_combat_actions_defend();
    }
    update_cur_weapon_offset_for_lancer();
}

extern float rgl_dt[]; // per-substep timestep

// One full agent update: action channels, horse parameters, the riderless
// corpse-edge check, visibility, entity parameters, the attached mission
// object's frame and the two voice-channel positions.
// WBRE_EQUIV _ZN5Agent5tick2Ev: same guards, corpse-edge timer math, attached-object frame transform
// (bit-identical float association) and copies; only block layout, register allocation and store
// widths differ (target re-checks input and keeps the canary check inline; ours tail-jumps the
// second sound call)
void Agent::tick2()
{
    if (input)
    {
        tick_action_channels(rgl_dt[2]);
        if (horse_agent_no >= 0)
            copy_params_from_horse();
        if (basic_game.mode != 1 && field_939c != 0 && field_9384 == 2 && rider_agent_no == -1)
        {
            unsigned long now = rgl_cur_msec[field_92f0];
            if ((float)(long long)(now - field_92f8) / 100000.0f > 10.0f)
            {
                if (position.x - cur_mission->bounds_min_x < 2.5f ||
                    position.y - cur_mission->bounds_min_y < 2.5f ||
                    cur_mission->bounds_max_x - position.x < 2.5f ||
                    cur_mission->bounds_max_y - position.y < 2.5f)
                {
                    field_92d4 = 1;
                    field_9384 = 3;
                    field_92f8 = now;
                    refresh_label_banner();
                }
            }
        }
        update_visibility();
        update_entity_parameters();
        if (attached_object >= 0 && status == 1)
        {
            rglStable_vector<Mission_object> &objs = cur_mission->mission_objects;
            Mission_object *volatile chunk = objs.chunks[attached_object >> 4];
            rglSkeleton *skel = input->skeleton;
            if (!skel->frames_valid)
            {
                skel->setup_frames();
                chunk = cur_mission->mission_objects.chunks[attached_object >> 4];
            }
            Mission_object &mo = chunk[attached_object & 15];
            const float *root = (const float *)skel->bones;
            rglMatrix_frame &f = input->frame;
            rglVec3 off;
            off.x = attach_offset_x / 100.0f + root[0x2e];
            off.y = attach_offset_y / 100.0f + root[0x2f];
            off.z = attach_offset_z / 100.0f + root[0x30];
            mo.m_1c.rot_s = f.rot_s;
            mo.m_1c.rot_f = f.rot_f;
            mo.m_1c.rot_u = f.rot_u;
            mo.m_1c.o.x = f.rot_u.x * off.z + (f.rot_f.x * off.y + f.rot_s.x * off.x) + f.o.x;
            mo.m_1c.o.y = f.rot_f.y * off.y + f.rot_s.y * off.x + f.rot_u.y * off.z + f.o.y;
            mo.m_1c.o.z = f.rot_s.z * off.x + f.rot_f.z * off.y + f.rot_u.z * off.z + f.o.z;
            mo.m_1c.o.w = 0.0f;
            if (mo.entity)
            {
                char *e = (char *)mo.entity;
                rglMat3 *em = (rglMat3 *)(e + 0x68);
                em->rot_s = f.rot_s;
                em->rot_f = f.rot_f;
                em->rot_u = f.rot_u;
                float *eo = (float *)(e + 0x98);
                eo[0] = mo.m_1c.o.x;
                eo[1] = mo.m_1c.o.y;
                eo[2] = mo.m_1c.o.z;
                eo[3] = 0.0f;
                *(unsigned char *)(e + 0x171) = 1;
            }
        }
        if (voice_channel_a >= 0)
            rgl_sound_manager.set_channel_position(voice_channel_a, input->frame.o);
        if (voice_channel_b >= 0)
            rgl_sound_manager.set_channel_position(voice_channel_b, input->frame.o);
    }
}

// WBRE_EQUIV _ZN5Agent20refresh_label_bannerEv: same lookups, flags and tint maths, but the target keeps the two label-visibility paths as separate blocks with the shared epilogue out of line (1153 vs 1086 bytes; block placement and register allocation only)
// Shows the agent's team banner and name label. The banner belongs to friends,
// the label to the agent the local player controls (faded towards the camera
// position the further it is), and both are scaled with the height of the
// agent's mount.
void Agent::refresh_label_banner()
{
    Agent_label_root *root = (Agent_label_root *)entity_ptrs[26];
    if (root == 0 || root->enabled == 0)
        return;
    Agent_label_entity *label = root->entity[0];
    Agent_label_entity *banner = root->entity[1];
    bool own = false;

    if (basic_game.mode != 0)
    {
        if (player_no < 0)
        {
            // No player of our own: the mission's player agent has to be one we
            // belong to, and its group has to hold an agent of ours.
            unsigned int g = group_no_client;
            if (g > 250)
                g = 250;
            int pa = cur_mission->player_agent_no;
            if (pa >= 0 && pa < cur_mission->agents.num_allocated)
            {
                Agent &other = cur_mission->agents[pa];
                if (other.valid && other.player_no == (int)g)
                {
                    Group_orders &group = cur_mission->teams[g].groups[troop_group_class(this)];
                    int id = group.field_0;
                    if (id >= 0 && id < cur_mission->agents.num_allocated)
                        own = cur_mission->agents[id].valid != 0;
                }
            }
        }
        label->visible = 0;
        int slot = multiplayer_data.selected_player_no;
        if (slot >= 0)
        {
            unsigned int team = this->team;
            if (team > 7)
                team = 7;
            if (multiplayer_data.players[slot].team == (int)team)
                label->visible = 1;
        }
    }
    else
    {
        int group_class = special_class;
        if (group_class < 0)
            group_class = troop_group_class(this);
        unsigned int team = group_no_client;
        if (team > 7)
            team = 7;
        label->visible = 0;
        if (controller == 1)
        {
            int id = cur_mission->teams[team].groups[group_class].field_0;
            if (id >= 0 && id < cur_mission->agents.num_allocated)
            {
                Agent &other = cur_mission->agents[id];
                if (other.valid)
                    own = cur_mission->player_agent_no == id;
            }
        }
        if (cur_mission->player_agent_no > 0 && cur_mission->is_friend(cur_mission->player_agent_no, no))
            label->visible = 1;
    }

    unsigned int color;
    if (own)
    {
        int visible = label->visible;
        banner->visible = visible;
        if (visible == 0)
            return;
        color = 0xd7ffffff;
    }
    else
    {
        banner->visible = 0;
        if (label->visible == 0)
            return;
        rglVec3 const &pos = input != 0 ? input->frame.o : position;
        float dy = cur_mission->camera_position.y - pos.y;
        float dx = cur_mission->camera_position.x - pos.x;
        float dist2 = dy * dy + dx * dx;
        if (dist2 > 600.0f)
            color = 0xffffffff;
        else if (!(dist2 >
                   400.0f)) // the target tests "not above", so a NaN distance tints like the near case
            color = 0xa5ffffff;
        else
        {
            int alpha = (int)(((dist2 - 400.0f) / 200.0f) * 90.0f + 165.0f);
            color = ((unsigned int)alpha << 24) | 0xffffff;
        }
    }
    label->color = color;
    banner->color = 0xcd00ff00;

    int mount = horse_agent_no;
    if (mount >= 0 && mount < cur_mission->agents.num_allocated)
    {
        Agent &ridden = cur_mission->agents[mount];
        if (ridden.valid)
        {
            root->scale = 2.9f * ridden.height_scale - (height_scale - 1.0f) * 1.5f;
            return;
        }
    }
    root->scale = 2.05f - (height_scale - 1.0f) * 0.06f;
}

// Weapon-class helper: the target keeps this out of line at @0x107cf00 (also
// called from do_ai_movement, handle_blows and shoot_missile); it maps the
// item kind to a proficiency stat column. The 1.011 reference computes the
// same factors inline in Agent::damage_factor.
static int weapon_speed_class(int item_id, bool offhand_used)
{
    int kind = item_kinds[item_id].properties & 0xff;
    if (kind == 8)
        return 3; // bow
    if (kind == 9)
        return 4; // crossbow
    if (kind == 10)
        return 5; // thrown
    if (kind == 0x10 || kind == 0x11)
        return 6; // pistol / musket
    if (kind == 4)
        return 2; // two-handed polearm
    return (kind != 2 && !offhand_used) ? 1 : 0;
}

// WBRE_WIP _ZNK5Agent16get_weapon_speedEib: semantically complete (matches the
// target's control flow, the 1.011 damage_factor chain and the real callees'
// register usage), but the target keeps the 0.01f swing-speed factor in xmm1
// across the get_weapon_item call -- the real callee never touches xmm
// registers -- while GCC 5.4 spills it to the stack; the equivalence fuzzer's
// call stub clobbers xmm1 with the second return eightbyte on every stubbed
// call, so the behaviour check reads the target's stale-register value against
// our spilled reload (gate seed 0xcdbd3567d72ec6b3 run #42: target=0xca5e0936
// vs ours=0xc70e1a88, identical 4-call sequence and memory reads)
float Agent::get_weapon_speed(int hand, bool mounted) const
{
    Item item;
    if (mounted)
    {
        int slot = wielded[hand];
        if (slot < 0)
            return 1.0f;
        item = item_slot[slot];
        if (item.item_id < 0)
            return 1.0f;
        if (hand != 0 && field_a10 != 0)
            return 1.0f;
    }
    else
    {
        item = get_weapon_item(hand);
        if (item.item_id < 0)
            return 1.0f;
    }

    float speed = (float)item.speed_rating() * 0.01f;
    int kind = item_kinds[item.item_id].properties & 0xff;

    if (kind <= 17 && ((0x3071cu >> kind) & 1))
    {
        int off_id = get_weapon_item(1).item_id;
        int cls = weapon_speed_class(item.item_id, off_id >= 0);
        float stat = cur_game->troop_kinds[troop_no].f2b8[cls];
        float frac = kind == 8 ? 0.11f : 0.07f;
        speed *= (float)(int)stat * 0.01f * frac + (1.0f - frac);
    }

    if (kind == 3 || kind == 4)
    {
        int off_id = get_weapon_item(1).item_id;
        if (off_id >= 0 || horse_agent_no >= 0)
        {
            speed -= 0.15f;
            if (item_kinds[item.item_id].properties & 0x200000)
                speed -= 0.05f;
        }
    }
    else if (kind == 7)
    {
        speed *= (float)cur_game->troop_get_skill_level(troop_no, 0x1a, true) * 0.03f + 1.0f;
    }

    if (basic_game.mode != 0)
    {
        speed *= (float)*(int *)((char *)&network_manager + 0x1c) * 0.03f + 0.94f;
    }
    else if (kind == 2 || kind == 3 || kind == 4)
    {
        if (no == cur_mission->player_agent_no)
        {
            if (rgl_config.m_at_0x50 > 2)
                speed *= (float)rgl_config.m_at_0x50 * 0.03f + 0.94f;
        }
        else
            speed *= (float)rgl_config.m_at_0x50 * 0.03f + 0.94f;
    }

    return speed;
}

// Direction `dir` turned by a random amount of at most aim_error radians, in a
// uniformly random direction: the target is a point on the circle of radius
// sin(tilt) around dir, its position on that circle picked by the azimuth. The
// random values come from the player's network synchroniser while hosting or
// when the agent belongs to a player, from the local generator otherwise.
// WBRE_EQUIV _ZN5Agent22get_dir_with_aim_errorE7rglVec3f: same observable behaviour (same get_player_with_agent_id / sincosf calls and arguments, same returns, same writes; sqrtss inlines here as in the target); only the rglVec3 by-value ABI (12-byte original vs 16-byte header), the target's zero-product terms being folded, and register/spill allocation differ
rglVec3 Agent::get_dir_with_aim_error(rglVec3 dir, float aim_error)
{
    float spread_range = aim_error + aim_error;

    // -1: no player, use the local generator.
    int player = -1;
    if (basic_game.mode != 0)
    {
        if (basic_game.mode == 1)
            player = 0;
        else if (controller == 0)
            player = multiplayer_data.get_player_with_agent_id(no);
    }

    int first, second;
    float scale;
    if (player >= 0)
    {
        Network_random_synch &synch = multiplayer_data.players[player].random_synch;
        first = synch.next() % 323482;
        second = synch.next() % 323482;
        scale = 323482.0f;
    }
    else
    {
        first = vc_rand() % 15817;
        second = vc_rand() % 15817;
        scale = 15817.0f;
    }

    float spread = ((float)first / scale - 0.5f) * spread_range;
    float angle = (float)second / scale * 6.2831854820251465f;

    float sin_a, cos_a, spread_sin, spread_cos;
    sincosf(angle, &sin_a, &cos_a);
    sincosf(spread, &spread_sin, &spread_cos);

    float zero_cos = spread_cos * 0.0f;
    float zero_sin = sin_a * 0.0f;
    float axis_cos = ((zero_cos + spread_sin) * cos_a) - zero_sin;
    float axis_sin = (cos_a * 0.0f) + sin_a * spread_sin;

    // Unit direction.
    float ux, uy, uz;
    float len = sqrtf(dir.y * dir.y + dir.x * dir.x + dir.z * dir.z);
    if (len > 0.0f)
    {
        float inv = 1.0f / len;
        ux = dir.x * inv;
        uy = dir.y * inv;
        uz = inv * dir.z;
    }
    else
    {
        ux = 0.0f;
        uy = 1.0f;
        uz = 0.0f;
    }

    // Unit direction of the horizontal part, and the axis to turn around.
    float zero_x = ux * 0.0f;
    float zero_z = uz * 0.0f;
    float zero_y = uy * 0.0f;
    float perp_y = uy - zero_z;
    float perp_x = zero_z - ux;
    float zero_r = zero_x - zero_y;
    float h = sqrtf(perp_x * perp_x + perp_y * perp_y + zero_r * zero_r);
    float side_x, side_y, roll;
    if (h > 0.0f)
    {
        float inv_h = 1.0f / h;
        side_x = perp_x * inv_h;
        side_y = perp_y * inv_h;
        roll = inv_h * zero_r;
    }
    else
    {
        // No horizontal part: any perpendicular will do.
        side_x = 1.0f;
        side_y = 0.0f;
        roll = 0.0f;
    }

    rglVec3 result;
    result.x = ((side_x * uz - roll * uy) * axis_cos) + ((spread_cos * ux) + (axis_sin * side_y));
    result.y = ((roll * ux - side_y * uz) * axis_cos) + ((uy * spread_cos) + (axis_sin * side_x));
    result.z = (roll * axis_sin + uz * spread_cos) + (axis_cos * (side_y * uy - ux * side_x));
    return result;
}
