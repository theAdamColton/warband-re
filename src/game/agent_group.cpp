// Agent_group: class leaders and group listeners.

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
