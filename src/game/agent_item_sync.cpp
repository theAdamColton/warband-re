// Agent client-side item replication setters.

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
