// Agent AI state, targeting and special classes.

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

// Tail-call helpers (defined elsewhere in this TU); forward declarations let
// the small Agent methods above emit a jmp (tail call) without inlining.
static int get_class_detail(const Agent *agent);
static void process_ai_path_detail(Agent *agent, const bool *flag);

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
// The live non-horse, non-friendly agent we are most likely engaging: rated
// by how directly we look at it (2D, plus 0.5, capped at 1.2) times its
// closeness 1/(dist + 0.5) (capped at 1); -1 if none rates above 0.07.
// WBRE_WIP _ZNK5Agent19get_immediate_enemyEv: register allocation and loop layout differ [demoted seed=0x5350038321ba2b07: run #40 (m4:0x3000000c=-1): stop mismatch: target=pages vs ours=fault:0x7]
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
void Agent::stop_running_away()
{
    ai_state = 4;
    decide_ai_simple_behavior();
}
void Agent::set_ai_move_mode_hold()
{
    field_8b6c = 0;
    field_8b64 = 0;
    num_path_points = 0;
    field_8b58 = 0;
    field_a78 = 0;
}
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
// The AI-mesh face under the agent, looked up again once the agent has moved:
// first the face itself, then its neighbours, then the whole mesh.
// WBRE_EQUIV _ZN5Agent11get_ai_faceEv: fails fuzz --runs 1500 --seed 0x9e3779b97f4a7c15 (run #1001): written pages differ: target_only=[] ours_only=['0x; was EQUIV: the neighbour search block layout and register use differ from the original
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
// WBRE_WIP _ZN5Agent18get_horse_to_mountEv: same search and scoring; register allocation and loop layout differ from the original [demoted seed=0xd5f87bea094295f3: run #78 (mvec:0x40f5b40): stop mismatch: target=fault:0x8 vs ours=pages]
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
