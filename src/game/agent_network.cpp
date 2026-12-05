// Agent network state sync: position, look direction and status setters.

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

// WBRE_EQUIV _ZN5Agent20is_updated_by_serverERKi: the two return-true paths are not merged
// Whether the server owns this agent's state in the given network mode.
// Whether this agent was updated by the server this tick: horses and horses'
// riders are always updated (their positions come from the server), while
// other human agents are only updated in modes 0 and 2.
bool Agent::is_updated_by_server(const int &mode)
{
    if ((mode == 0 && horse_agent_no > 0) || mode == 2)
        return type == 1;
    return true;
}
void Agent::set_group_no_client(const int &group_no)
{
    group_no_client = group_no;
}
// True when the action is one of the musket-ready actions (bits 0 and 12 of
// the 0x9001 mask, offset from 0xb6, i.e. actions 0xb6 and 0xc2).
void Agent::set_hit_points_client(const int &hp)
{
    float f = (float)hp;
    hit_points_f = f;
    hit_points_i = (int)ceilf(f);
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
// WBRE_WIP _ZN5Agent21set_look_dir_z_clientERKf: the target has a stack guard and a different block layout [demoted seed=0x1b853d0d5446f549: run #55 (small): return (i32) differs: target=0x0 vs ours=0x3]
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
// WBRE_WIP _ZN5Agent19set_position_clientERK7rglVec3: equivalent, but equiv.py passes the by-value rglVec3 in a GPR and so compares the unused rcx as the bool arg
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
