// Agent meshes and visual state.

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
// WBRE_EQUIV _ZN5Agent24add_blood_to_body_meshesERK7rglVec3f: identical collection,
// clamps and per-LOD frame choice; GCC 5.4 keeps the size clamp in registers and
// lays the two collection loops out with a different frame layout
// Paints blood onto the meshes of the agent's skeleton near `pos`.
void Agent::add_blood_to_body_meshes(const rglVec3 &pos, float amount)
{
    // The size cap is the binary's constant 0x3efae147, one ulp under 0.49f.
    float size = amount * amount * 0.036f;
    if (!(size < 0.0f) && 0.48999998f < size)
        size = 0.48999998f;
    float strength = amount * 0.07f;
    if (!(strength < 0.0f) && 1.0f < strength)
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
