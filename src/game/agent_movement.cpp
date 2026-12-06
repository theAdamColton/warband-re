// Agent movement: speeds, body rotation, turning and stepping.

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
// Stance ids 12-15 index past the twelve real entries; the binary picks up the denormals
// (bit patterns 0x3c..0x154) of the rodata array that follows it, so spell them out.
static const Ride_rotation_limits ride_rotation_limits[16] = {
    {0.0f, 0.0f},
    {-0.5f, 3.14159265f},
    {-1.3f, 2.8f},
    {-1.5f, 2.5f},
    {-3.0f, 1.0f},
    {-2.0f, 2.0f},
    {-1.5f, 2.4f},
    {-2.0f, 2.0f},
    {-2.0f, 2.0f},
    {-0.65f, 0.75f},
    {-1.3f, 3.0f},
    {-2.0f, 2.0f},
    {8.407790785948902e-44f, 1.401298464324817e-43f},
    {1.961817850054744e-43f, 2.5223372357846707e-43f},
    {3.0828566215145976e-43f, 3.643376007244524e-43f},
    {4.203895392974451e-43f, 4.764414778704378e-43f},
};
// WBRE_EQUIV _ZN5Agent30handle_body_rotation_horsebackERKf: identical arithmetic; only
// scheduling differs (the target loads the max after the min store and constant-folds the
// min in the not-riding branch, we load both limits up front).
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
__attribute__((noinline)) static void attack_info_stub(int const &action, int &which, int &atk_type)
{
    Agent::get_attack_action_info(action, which, atk_type);
}
// Turns the movement direction towards `dir`, limited by the current actions
// and the kick velocity, and blends the turn step over several frames.
// WBRE_EQUIV _ZN5Agent28set_movement_dirf_restrictedERKfS1_: same logic and branches, but the target
// calls get_attack_action_info out of line (keeping which/atk_type in stack slots next to the sincosf
// outputs) while the weak class-static helper gets inlined here; the target also materialises its float
// constants RIP-relative into different registers and expands the rate caps with minss vs branches
// (register allocation, block placement and constant pooling only)
void Agent::set_movement_dirf_restricted(const float &dir, const float &dt)
{
    float angle = dir - face_angle;
    while (angle < -3.1415927f)
        angle += 6.2831855f;
    while (angle > 3.1415927f)
        angle -= 6.2831855f;
    get_weapon_item(0);
    float blend_decay = turn_blend - 4.0f * dt;
    turn_blend = blend_decay < 0.0f ? 0.0f : blend_decay;

    float rate = 40.0f;
    if (basic_game.mode == 1 && no != cur_mission->player_agent_no)
        rate = 20.0f;

    int which = -1;
    int atk_type = -1;
    if (action_slot[1].state >= 0)
        attack_info_stub(action_slot[1].state, which, atk_type);

    bool attack_capped = false;
    if (action_slot[0].state == 0x18)
        rate = rate < 7.0f ? rate : 7.0f;
    if (!(integrate_flag & 1))
        rate = std::min(rate, 16.0f);
    if (which == 0)
    {
        if ((unsigned)(atk_type - 1) <= 1)
        {
            rate = rate < 14.0f ? rate : 14.0f;
            attack_capped = true;
        }
        else
            rate = std::min(rate, module_ini_options.field_1b4 ? 11.0f : 16.0f);
    }
    else if (which == 1)
    {
        if ((unsigned)(atk_type - 1) <= 1)
        {
            rate = rate < 7.0f ? rate : 7.0f;
            attack_capped = true;
        }
        else
            rate = std::min(rate, module_ini_options.field_1b4 ? 11.0f : 16.0f);
    }
    if (!attack_capped && controller == 1)
        rate = std::min(rate, 15.0f);

    if (type == 0)
    {
        float len_sq = kick_vel_y * kick_vel_y + kick_vel_x * kick_vel_x;
        if (len_sq > 0.01f)
            rate = std::min(rate, 60.0f / (sqrtf(len_sq) + 0.1f));
    }

    float lim;
    if (turn_rate_limit > rate)
        lim = rate;
    else
        lim = turn_rate_limit * (1.0f - 5.0f * dt) + 5.0f * dt * rate;
    turn_rate_limit = lim;

    float blend;
    if (lim < 30.0f)
    {
        float b = 13.0f * dt + turn_blend;
        if (b > 0.5f)
            b = 0.5f;
        turn_blend = b;
        blend = 1.0f - b;
    }
    else
        blend = 1.0f - turn_blend;

    float step;
    if (-lim * dt > angle)
        step = -lim * dt;
    else
        step = lim * dt < angle ? lim * dt : angle;
    float frac = 10.0f * dt < 1.0f ? 10.0f * dt : 1.0f;
    float delta = (turn_blend * frac + blend) * step;
    face_angle += delta;
    while (face_angle < -3.1415927f)
        face_angle += 6.2831855f;
    while (face_angle > 3.1415927f)
        face_angle -= 6.2831855f;
    float s, c;
    sincosf(face_angle, &s, &c);
    facing.z = 0;
    facing.y = 0.0f * s + c;
    facing.x = 0.0f * c - s;
    turn_accum = turn_accum * (1.0f - 4.0f * dt) + delta;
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
