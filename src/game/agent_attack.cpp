// Agent attack/defence action selection (see include/agent.h for the class layout).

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
// No rgl_mesh_lod.h here on purpose: it pulls in rgl_skeleton_frames.h, which would let
// player_attack_dir inline rglSkeleton::setup_frames(); the target calls it out of line.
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

float get_move_look_angle_dif(const rglVec2 &move, const rglVec2 &look);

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
// Attack direction (0 thrust, 1 right, 2 left, 3 overhead) for the player's
// next swing, chosen by rgl_config.control_attack_direction: 1/2 read this
// frame's mouse movement (mode 2 reverses both axes), 3 the last direction
// key pressed, anything else projects the target onto the camera frame.
// The target arrives packed as (page << 4 | slot) and is looked up in the
// agent pool; a type-0 target is measured from its animated skeleton bone,
// any other kind from its position raised 0.7. The camera frame Mission
// stores at +0xd8ec is the frame Tactical_window passed to set_camera_frame
// with its forward/up axes pre-rotated about the side axis by a quarter turn
// (cos folded to -4.3711388e-08, sin to -1), and the dot products below take
// the target-minus-camera vector's components z, y, x in that order. When the
// player rides, the horse's speed and the look/move angle difference steer
// the choice between the two side directions. The direction is finally
// checked for the right hand (0); the fallback is returned when it is not
// usable.
// WBRE_EQUIV _ZNK5Agent17player_attack_dirEi: register allocation and block layout differ; the camera floats spill to different stack slots (0x48 vs 0x40 frame) and the mouse/key blocks lay out inline instead of at the tail (1457 vs 1418 bytes)
int Agent::player_attack_dir(int enemy) const
{
    int dir;
    int alt;
    int mode = rgl_config.control_attack_direction;
    if ((unsigned)(mode - 1) <= 1)
    {
        float dy = rgl_keys.mouse_dy * rgl_config.mouse_sensitivity;
        if (rgl_config.invert_mouse_y)
            dy = -dy;
        float dx = rgl_keys.mouse_dx;
        if (mode == 2)
        {
            dx = -dx;
            dy = -dy;
        }
        if (!(dx > dy))
        {
            alt = 0;
            dir = (!(-dy > dx)) * 2 + 1;
        }
        else
        {
            alt = (dx <= -dy) * 3;
            dir = (-dy < dx) * 2;
        }
    }
    else if (mode == 3)
    {
        int key = cur_mission->last_key_press;
        if (key == 0)
        {
            dir = 3;
            alt = 0;
        }
        else if (key == 1)
        {
            dir = 0;
            alt = 3;
        }
        else if (key == 2)
        {
            dir = 2;
            alt = 0;
        }
        else
        {
            dir = (key == 3) * 2 - 1;
            alt = 0;
        }
    }
    else
    {
        const Agent &target = cur_mission->agents[enemy];
        if (target.input == nullptr)
            return 0;
        const float *cam = (const float *)((const char *)cur_mission + 0xd8ec);
        float sx = cam[0], sy = cam[1], sz = cam[2];  // 0xd8ec side axis
        float fx = cam[4], fy = cam[5], fz = cam[6];  // 0xd8fc forward axis
        float ux = cam[8], uy = cam[9], uz = cam[10]; // 0xd90c up axis
        const rglVec3 &cam_o = cur_mission->camera_position;
        // The quarter-turn rotation of the forward/up axes about the side
        // axis, with its sine and cosine folded to constants.
        const float quarter_cos = -4.371138828673793e-08f;
        float fa = fz * quarter_cos - uz;
        float fb = fy * quarter_cos - uy;
        float fc = fx * quarter_cos - ux;
        float ga = uz * quarter_cos + fz;
        float gb = uy * quarter_cos + fy;
        float gc = ux * quarter_cos + fx;
        float dx, dy, dz;
        if (target.type != 0)
        {
            dz = 0.7f + target.position.z;
            dy = target.position.y;
            dx = target.position.x;
        }
        else
        {
            rglSkeleton *skel = target.input->skeleton;
            if (!skel->frames_valid)
                skel->setup_frames();
            const float *bone = (const float *)((const char *)skel->bones + 0x1540);
            float b0 = bone[0], b1 = bone[1], b2 = bone[2];
            const rglMatrix_frame &frame = target.frame;
            dz = (frame.rot_s.z * b0 + frame.rot_f.z * b1) + frame.rot_u.z * b2 + frame.o.z;
            dy = (frame.rot_s.y * b0 + frame.rot_f.y * b1) + frame.rot_u.y * b2 + frame.o.y;
            dx = (frame.rot_s.x * b0 + frame.rot_f.x * b1) + frame.rot_u.x * b2 + frame.o.x;
        }
        dz -= cam_o.z;
        dy -= cam_o.y;
        dx -= cam_o.x;
        float denom = fa * dz + (fb * dy + fc * dx);
        float num_z = ga * dz + (gc * dx + gb * dy);
        float num_x = sz * dz + (sy * dy + sx * dx);
        float inv = 1.0f / denom;
        float locz = num_z * inv;
        float locx = num_x * inv;
        float a = 0.4f * locz;
        if ((!(a - 0.02f > locx)) || (!(-0.02f - a > locx)))
        {
            if ((!(locx > a + 0.02f)) || (!(locx > 0.02f - a)))
            {
                if (!(-0.1f > locz))
                {
                    dir = 0;
                    alt = (locx > 0.0f) + 1;
                }
                else
                {
                    dir = 3;
                    alt = 0;
                }
            }
            else
            {
                dir = 2;
                alt = 0;
            }
        }
        else
        {
            dir = 1;
            alt = 0;
        }
        if (horse_agent_no >= 0)
        {
            rglVec2 look;
            look.x = look_dir.x;
            look.y = look_dir.y;
            float v = get_move_look_angle_dif(*(const rglVec2 *)&facing, look);
            const Agent &horse = cur_mission->agents[horse_agent_no];
            if (horse.kick_vel_y > 1.0f)
            {
                dir = (!(v < 0.0f)) + 1;
                alt = 0;
            }
            else if (dir == 2)
            {
                if (v < 0.0f)
                    dir = 1;
            }
            else if (dir == 1)
            {
                if (v > 0.0f)
                    dir = 2;
            }
        }
    }
    if (check_attack_dir_validity(0, dir))
        return dir;
    return alt;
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
// WBRE_EQUIV _ZNK5Agent15get_weapon_itemEi: only the inlined get_weapon_item_ref address form differs ((slot + 0x134) * 8 + 4 vs +0x9a0)
// The item in a hand; for a slot in alternate mode, the item's alternative
// kind (the next item kind). item_id is -1 when the hand is empty.
__attribute__((noinline)) Item Agent::get_weapon_item(int hand) const
{
    Item item;
    item.item_id = -1;
    int slot = wielded[hand];
    if (slot >= 0 && item_slot[slot].item_id >= 0 && (hand == 0 || field_a10 == 0))
    {
        item.item_id = item_slot[slot].item_id;
        item.cur_ammo = item_slot[slot].cur_ammo;
        if (alternate_mode[slot] && (item_kinds[item.item_id].properties & 0x20000000))
            item.item_id++;
    }
    return item;
}
int Agent::get_weapon_item_props(int hand) const
{
    Item item = get_weapon_item(hand);
    if (item.item_id < 0)
        return 0;
    return (int)item_kinds[item.item_id].properties;
}
// Ready/release actions for defending in the direction given by dir_flags
// (0x10000 up, 0x2000 right, 0x4000 left, else down): shield block with a
// shield, a parry by the weapon's parry capability, else a bare-hand block.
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
