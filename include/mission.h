// Reconstructed Mission (the running scene) and its scene-prop instances:
// the members the script interpreter reads, at their absolute offsets. Pads
// stand in for the rest of each class (including vtables).

#ifndef WBRE_MISSION_H
#define WBRE_MISSION_H

#include <pthread.h>

#include "agent.h"
#include "game.h"
#include "mob_kind.h"
#include "rgl_containers.h"
#include "rgl_random.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_gl_common.h"
#include "../src/rgl/rgl_ai_mesh.h"
#include "../src/rgl/rgl_physics_manager.h"
#include "../src/rgl/rgl_scene.h"
#include "../src/rgl/rgl_particle_system_manager.h"
#include "../src/rgl/rgl_strategic_entity.h"
#include "../src/game/fading_out_entity.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_timer.h"
#include "missile.h"
#include "mission_template.h"
#include "rgl_sound_manager.h"
#include "terrain_gen_window.h"
#include "troop.h"

// Engine-wide bit table: entry n holds 1 << n (0x19dc740, 64 entries).
extern unsigned long long _rgl_two_to_the_power_table[64];

class Multiplayer_data;
extern Multiplayer_data multiplayer_data;

class rglScene;
class rglCapsule;
class rglAI_mesh_face;
class rglMeta_mesh;
class rglStrategic_entity;
class Network_buffer;

// A scene-prop instance placed in the mission; 0x2b8 bytes.
class Mission_object
{
  public:
    void prune_after_secs(const float &secs);
    void make_sound(bool flag, int sound, int priority);
    // start_up() is declared but not reconstructed; see src/game/mission_object.cpp.
    void start_up(bool const &flag);
    void tick(float dt);

    void setup_animation(const rglMatrix_frame &frame, const float &duration, const int &timer_type,
                         const float &speed)
    {
        tick(0.0f);
        if (m_16c >= 0)
        {
            float elapsed = (float)(long)(rgl_cur_msec[m_178] - m_180) / 100000.0f;
            if (m_170 > elapsed)
            {
                float f = (elapsed / m_170) * m_18c;
                m_198 = m_19c + f;
                m_190 = m_190 + f;
            }
        }
        if (speed != 0.0f)
        {
            m_194 = true;
            m_19c = m_198;
        }
        else
        {
            m_19c = 0.0f;
            m_194 = false;
        }
        m_11c = m_1c;
        m_dc = frame;
        m_16c = timer_type;
        m_170 = duration;
        m_188 = 0;
        m_180 = rgl_cur_msec[m_178];
        m_18c = speed;
    }

    Mission_object() : m_178(2), m_180(rgl_cur_msec[2]), m_1a0(2), m_1a8(rgl_cur_msec[2])
    {
        prune_timer_type = 2;
        m_14 = 0;
        m_18 = -1;
        prune_msec = rgl_cur_msec[2];
        meta_type = 0;
        sub_kind_no = 0;
        m_258 = 0;
        m_25c = 0;
        entity = 0;
        m_278 = -1;
        m_16c = -1;
        m_dc.identity();
        m_170 = 1.0f;
        m_15c.x = 1.0f;
        m_15c.y = 1.0f;
        m_15c.z = 1.0f;
        prune = false;
        m_194 = false;
        m_19c = 0.0f;
        m_198 = 0.0f;
        m_190 = 0.0f;
        m_2b0 = -1;
    }

    virtual ~Mission_object() {}

    int valid; // 0x008 slot in use (rglStable_vector)
    union
    {
        int m_00c; // 0x00c id sent with the make-sound network event
        int no;    // 0x00c id handed out by rglStable_vector
    };
    char pad_10[0x14 - 0x10]; // 0x010
    int m_14;                 // 0x014
    int m_18;                 // 0x018
    rglMatrix_frame m_1c; // 0x01c current animation frame (o replaced by the attached-agent offset in tick2)
    char pad_5c[0x9c - 0x5c];        // 0x05c
    rglMatrix_frame m_9c;            // 0x09c frame read by prop_instance_get_starting_position
    rglMatrix_frame m_dc;            // 0x0dc source animation frame
    rglMatrix_frame m_11c;           // 0x11c animation start frame
    rglTrueVec3 m_15c;               // 0x15c
    char pad_168[0x16c - 0x168];     // 0x168
    int m_16c;                       // 0x16c animation timer (-1 none)
    float m_170;                     // 0x170 animation duration
    int m_174;                       // 0x174
    int m_178;                       // 0x178 animation timer type
    char pad_17c[0x180 - 0x17c];     // 0x17c
    unsigned long m_180;             // 0x180 animation start msec
    int m_188;                       // 0x188
    float m_18c;                     // 0x18c animation speed
    float m_190;                     // 0x190 animation accumulated distance
    bool m_194;                      // 0x194 animation running
    char pad_195[0x198 - 0x195];     // 0x195
    float m_198;                     // 0x198 animation accumulated position
    float m_19c;                     // 0x19c animation previous position
    int m_1a0;                       // 0x1a0
    char pad_1a4[0x1a8 - 0x1a4];     // 0x1a4
    unsigned long m_1a8;             // 0x1a8
    char pad_1b0[0x1b4 - 0x1b0];     // 0x1b0
    int meta_type;                   // 0x1b4 mission object type (scene prop = 0)
    int sub_kind_no;                 // 0x1b8 scene prop kind
    char pad_1bc[0x1c0 - 0x1bc];     // 0x1bc
    rglString m_1c0;                 // 0x1c0
    int m_258;                       // 0x258
    int m_25c;                       // 0x25c
    char pad_260[0x268 - 0x260];     // 0x260
    rglEntity *entity;               // 0x268 the prop's scene entity
    float m_270;                     // 0x270 requested size (<=0: use m_274)
    float m_274;                     // 0x274 size actually in use (100.0 when m_270 <= 0)
    int m_278;                       // 0x278
    char pad_27c[0x280 - 0x27c];     // 0x27c
    bool prune;                      // 0x280 remove once prune_msec is reached
    char pad_281[0x288 - 0x281];     // 0x281
    int prune_timer_type;            // 0x288 rgl_cur_msec index
    long prune_msec;                 // 0x290
    std::vector<long long> attached; // 0x298 attached buffer (vector begin/finish/end); deep-copied
    int m_2b0;                       // 0x2b0 sound handle; reset to -1 while the entity exists
    char pad_2b4[0x2b8 - 0x2b4];     // 0x2b4
};

// Orders given to one group (troop class) of a team; 0x10c0 bytes.
struct Group_orders
{
    int field_0;    // 0x00
    int field_4;    // 0x04
    int field_8;    // 0x08
    int field_c;    // 0x0c
    int fire_order; // 0x10 0 fire at will, 1 hold fire (module option 0x184 set)
    char pad_14[0x3c - 0x14];
    int group_no; // 0x3c index of this group within its team
    char pad_40[0x58 - 0x40];
    int hold_fire; // 0x58 0 none, 1 hold, else release
    char pad_5c[0x60 - 0x5c];
    rglVec3 position;                // 0x60 formation anchor
    rglVec3 formation_pos;           // 0x70 position agents of the group are sent to
    rglAI_mesh_face *formation_face; // 0x80 AI mesh face of formation_pos
    float dir_x;                     // 0x88 formation facing
    float dir_y;                     // 0x8c
    char pad_90[0x98 - 0x90];
    int num_special;  // 0x98 agents set to this group by set_special_class
    int gap_distance; // 0x9c spacing between ranks/files
    char pad_a0[0xb4 - 0xa0];
    int follow_group; // 0xb4 group this one follows, -1 none
    char pad_b8[0x10c0 - 0xb8];
};

// One mission team; 0x20 bytes. Holds the orders of its 9 groups.
struct Mission_team
{
    char pad_0[0x10];
    Group_orders *groups;     // 0x10
    Group_orders *groups_end; // 0x18 one past the team's groups
};

// Per-team agent counts kept by the mission; 0x18 bytes.
struct Mission_team_count
{
    int count_0; // 0x00
    int count_1; // 0x04
    char pad_8[0x18 - 0x8];
};

// One entry of the player control record ring; 0x118 bytes at 0xdbd0.
struct Player_control_record
{
    int type;                    // 0x000
    float look_yaw_extra;        // 0x004
    float look_dir_x;            // 0x008
    float look_dir_y;            // 0x00c
    float look_dir_z;            // 0x010
    float look_dir_w;            // 0x014
    float look_turn_rate;        // 0x018
    float look_turn_time;        // 0x01c
    unsigned int agent_flags_lo; // 0x020
    unsigned int agent_flags_hi; // 0x024
    bool face_look_dir;          // 0x028
    char pad_29[0x2c - 0x29];    // 0x029
    float field_dt;              // 0x02c
    char pad_30[0x30 - 0x30];    // 0x030
    Agent *anim_record_agent;    // 0x030
    float kick_vel_x;            // 0x038
    float kick_vel_y;            // 0x03c
    float face_angle;            // 0x040
    rglVec3 position;            // 0x044
    float field_9258;            // 0x054
    int integrate_flag;          // 0x058
    unsigned int gait_flags;     // 0x05c
    rglQuad *ground_quad;        // 0x060
    rglMatrix_frame input_frame; // 0x068
    rglVec3 position_delta;      // 0x0a8
    rglVec3 vel;                 // 0x0b8
    rglVec3 pos_vel;             // 0x0c8
    float field_2a0;             // 0x0d8
    float field_2a4;             // 0x0dc
    int integrate_dt;            // 0x0e0
    int field_9310_dt;           // 0x0e4
    int action_slot0_state;      // 0x0e8
    int action_slot0_field8;     // 0x0ec
    int action_slot0_action_id;  // 0x0f0
    int action_slot1_state;      // 0x0f4
    float pose_blend;            // 0x0f8
    int equipment_weight;        // 0x0fc
    int rider_agent_no;          // 0x100
    float field_9450;            // 0x104
    char pad_108[0x10c - 0x108]; // 0x108
    float turn_rate_limit;       // 0x10c
    float turn_blend;            // 0x110
    char pad_114[0x118 - 0x114]; // 0x114
};

// One entry of the player's animation record ring; 0x18 bytes.
struct Player_animation_record
{
    Agent *agent; // 0x00
    int field_8;  // 0x08
    int field_c;  // 0x0c
    int field_10; // 0x10
};

// One mission spawn entry (the Mission_template::entries array); 0x84 bytes.
struct Mission_entry
{
    int site_point;           // 0x00 spawn frame index (Mission+0xb10, 0x138 stride)
    int flags;                // 0x04 0x4: fixed amount, 0x8: one, 0x10: site area, 0x40/0x80: team,
                              // 0x2000000/0x2000004: the amount is passed in
    int field_8;              // 0x08 add_agent argument
    char pad_c[0x18 - 0xc];   // 0x0c
    int remaining;            // 0x18 spawns left
    int spawned;              // 0x1c spawns done
    int field_20;             // 0x20 add_agent argument
    int field_24;             // 0x24 add_agent argument
    int items[10];            // 0x28 add_agent int* argument (override items)
    int default_field_8;      // 0x50 module value of field_8 (restored by opcode 1911)
    int default_field_24;     // 0x54 module value of field_24
    int default_items[10];    // 0x58 module value of items
    char pad_80[0x84 - 0x80]; // 0x80
};

// One spawn-frame slot of the mission (Mission+0xb10, indexed by
// Mission_entry::site_point); 0x138 bytes, passed to add_agent as the spawn
// position (its first 0x40 bytes are an rglMatrix_frame).
struct Site_point_frame
{
    rglMatrix_frame frame;  // 0x00 the spawn frame handed to add_agent (o is the spawn position)
    char pad_40[0x40];      // 0x40
    rglMatrix_frame backup; // 0x80 the last frame this site point settled on
    int flip_no;            // 0xc0 round number; alternates the sample direction each round
    int tries;              // 0xc4 samples taken in the current round (reset by a flip)
    char pad_c8[8];         // 0xc8
    int msec_index;         // 0xd0 index into rgl_cur_msec
    unsigned long msec;     // 0xd8 rgl_cur_msec[msec_index] sampled by refresh_site_point
    float field_e0;         // 0xe0 set to 0.1 by refresh_site_point
    char pad_e4[0xc];       // 0xe4
    rglQuad *quad;          // 0xf0 the ground quad found under the spawn position
    char pad_f8[0x138 - 0xf8];
};

// One element of the Site's scene-map region (Site+0x3e8, 0xf8-byte stride)
// tick_entries reads to test whether an area still holds agents.
struct Site_map_entry
{
    char pad_0[0x10]; // 0x00
    long f_10;        // 0x10
    char pad_18[0x20 - 0x18];
    long f_20; // 0x20
    long f_28; // 0x28
    long f_30; // 0x30
    long f_38; // 0x38
    char pad_40[0x48 - 0x40];
    long f_48; // 0x48
    char pad_50[0xf8 - 0x50];
};

// One loaded skybox entry as read by Mission::add_particle_systems: the
// ambient colour at 0x140 and its additive twin at 0x150 (the same bytes as
// the per-TU Skybox_entry/Skybox_flare_entry layouts elsewhere). The fields
// are volatile because the target reads all six at function entry, before
// the guards; a plain read lets GCC 5.4 sink them into the one branch that
// uses them, which would skip the load (and its fault on a null skyboxes
// pointer) that the target performs.
struct Mission_skybox_ambient
{
    char pad_0[0x140];
    volatile float f_140;
    volatile float f_144;
    volatile float f_148;
    char pad_14c[0x150 - 0x14c];
    volatile float f_150;
    volatile float f_154;
    volatile float f_158;
    char pad_15c[0x170 - 0x15c]; // the skyboxes array stride is 0x170 (target: imul 0x170)
};

// The module.ini flag at 0x1b0 as read by Mission::add_particle_systems
// (module_ini_options carries a different local layout in each TU, see
// game_party_counts.h).
struct Mission_module_options
{
    char pad_0[0x1b0];
    int particle_flag; // 0x1b0 keeps the systems on when the config flag is off
};

// A group's leader: the agent with the highest score in multiplayer, else the
// highest level (heroes +50); agents not under AI control (players) always win.
// One group (troop class) of a mission team, 0x10c0 bytes. Named
// Agent_group_class (as in src/game/agent_group.cpp) to match the original's
// vector element type: the vector<T>::_M_emplace_back_aux instantiation then
// carries the original's mangled name, keeping the growth path an out-of-line
// call in both builds. Construction starts the four order timers.
class Agent_group_class
{
  public:
    bool is_new_leader_better(const int &agent_no) const;

    Agent_group_class()
    {
        for (int t = 0; t < 4; t++)
        {
            *(int *)((char *)this + 0x18 + t * 0x10) = 2;
            *(unsigned long *)((char *)this + 0x20 + t * 0x10) = rgl_cur_msec[2];
        }
    }

    int leader_agent_no; // 0x00
    char pad_04[0x5c - 0x04];
    int field_5c; // 0x5c
    char pad_60[0x10c0 - 0x60];
};

// Resets a team (the team number, then its nine group records) to nine fresh
// records. Duplicates the static helper of the same name in
// src/game/multiplayer_data.cpp: the target's unnamed 473B helper at 0xf312b0
// is called only by start_new_party_encounter_mission.
static void init_team_groups(char *team, const int &team_no)
{
    *(int *)(team + 0) = team_no;
    std::vector<Agent_group_class> *groups = (std::vector<Agent_group_class> *)(team + 8);
    groups->clear();
    for (int i = 0; i < 9; i++)
    {
        groups->push_back(Agent_group_class());
        char *g = (char *)&groups->back();
        *(float *)(g + 0x60) = 20.0f;
        *(float *)(g + 0x64) = 20.0f;
        *(float *)(g + 0x68) = 20.0f;
        *(int *)(g + 0x04) = 0;
        *(int *)(g + 0x08) = 0;
        *(int *)(g + 0x0c) = 3;
        *(int *)(g + 0x10) = 1;
        *(int *)(g + 0x58) = 0;
        *(int *)(g + 0x00) = -1;
        *(int *)(g + 0x5c) = -1;
        *(float *)(g + 0x88) = 0;
        *(float *)(g + 0x8c) = 0.001f;
        *(int *)(g + 0x90) = 0;
        *(int *)(g + 0x9c) = 4;
        *(int *)(g + 0xa0) = 2;
        *(rglVec3 *)(g + 0xa4) = *(rglVec3 *)(g + 0x60);
        *(long long *)(g + 0x80) = 0;
        *(int *)(g + 0x70) = 0;
        *(int *)(g + 0x74) = 0;
        *(int *)(g + 0x78) = 0;
        *(int *)(g + 0xb4) = -1;
        *(int *)(g + 0x98) = 0;
        *(int *)(g + 0xb8) = 0;
    }
}

class Mission
{
  public:
    rglScene *scene;                          // 0x0000
    rglStable_vector<Agent> agents;           // 0x0008
    char pad_40[0x60 - 0x40];                 // 0x0040
    rglStable_vector<Missile> missiles;       // 0x0060
    char pad_98[0xa0 - 0x98];                 // 0x0098
    std::vector<int> stuck_object_nos;        // 0x00a0 scene-prop instances a missile stuck into
    std::vector<rglMeta_mesh *> stuck_meshes; // 0x00b8 the meshes added for them
    int player_agent_no;                      // 0x00d0
    int field_d4;                             // 0x00d4 set to -1 when a new party encounter starts
    Item item_slots[96];                      // 0x00d8 backup copies of agent items
    Item extra_item_slots[10];                // 0x03d8 backup copies of agent items
    char pad_428[0x4c0 - 0x428];              // 0x0428
    unsigned char field_4c0;                  // 0x04c0 set when the local player is assigned to an agent
    char pad_4c1[0xa6e0 - 0x4c1];             // 0x04c1
    Mission_team teams[251];                  // 0xa6e0, 0xc640
    char pad_a7e0[0xc64c - 0xc640];           // 0xc640
    int team_relations[8][16];                // 0xc64c -1 enemy, 0 neutral, 1 friend
    char pad_c84c[0xc858 - 0xc84c];           // 0xc84c
    int mission_template_no;                  // 0xc858
    int scene_no;                             // 0xc85c index into cur_game->sites
    int field_c860;                           // 0xc860 third int of start_new_party_encounter_mission
    bool battle_started;                      // 0xc864 set by setup_battle_scene
    int attached_parties[2][128];             // 0xc868/0xca68 party ids attached to each side
    int attached_counts[2];                   // 0xcc68/0xcc6c running count in each list
    int field_cc70;                           // 0xcc70 reinforcement team state read by add_reinforcements
    int field_cc74;                           // 0xcc74 the second team state add_reinforcements reads
    char pad_cc78[0xcc88 - 0xcc78];           // 0xcc78
    Mission_team_count team_counts[8];        // 0xcc88
    char pad_cd48[0xcda8 - 0xcd48];           // 0xcd48
    unsigned char field_cda8;                 // 0xcda8 cleared when a new party encounter starts
    char pad_cda9[0xceb0 - 0xcda9];           // 0xcda9
    void *field_ceb0_ptrs[3]; // 0xceb0 vector-shaped triple (start/finish/end), cleared on mission start
    char pad_cec8[0xd774 - 0xcec8]; // 0xcec8
    int field_d774;                 // 0xd774
    char pad_d778[0xd77c - 0xd778]; // 0xd778
    unsigned int field_d77c;        // 0xd77c bit 0: the player stands with a weapon
    float field_d780;               // 0xd780
    float field_d784;               // 0xd784
    float field_d788;               // 0xd788
    float field_d78c;               // 0xd78c
    float bounds_min_x;             // 0xd790 scene walkable area
    float bounds_min_y;             // 0xd794
    float bounds_max_x;             // 0xd798
    float bounds_max_y;             // 0xd79c
    float water_level;              // 0xd7a0
    char pad_d7a4[4];               // 0xd7a4
    unsigned char field_d7a8;       // 0xd7a8 cleared when a new party encounter starts
    bool no_agent_sounds;           // 0xd7a9 agents make no step sounds
    char pad_d7aa[0xd7ec - 0xd7aa]; // 0xd7aa
    char field_d7ec[0x10];          // 0xd7ec copy of the player agent's position (qwords at +0/+8)
    char pad_d7fc[0xd848 - 0xd7fc]; // 0xd7fc
    rglEntity *edit_cursor;         // 0xd848 map-editor selection cursor entity
    char pad_d850[0xd860 - 0xd850]; // 0xd850
    rglEntity *edit_sel_marker;     // 0xd860 map-editor selection marker entity
    char pad_d868[0xd870 - 0xd868]; // 0xd868
    rglEntity *edit_object;         // 0xd870 map-editor object entity
    char pad_d878[0xd8cc - 0xd878]; // 0xd878
    int weather_mode;               // 0xd8cc 1: agents move 10% slower
    int field_d8d0;    // 0xd8d0 ground kind; 4: snow (the hoof dust switches to its snow variant)
    int skybox_no;     // 0xd8d4
    float skybox_fade; // 0xd8d8 sun-flare fade divisor (150 / this)
    char pad_d8dc[0xd8e8 - 0xd8dc];                  // 0xd8dc
    int field_d8e8;                                  // 0xd8e8 set to -1 when a new party encounter starts
    float field_d8ec;                                // 0xd8ec set to 1.0 when a new party encounter starts
    float field_d8f0;                                // 0xd8f0
    float field_d8f4;                                // 0xd8f4
    char pad_d8f8[4];                                // 0xd8f8
    float field_d8fc;                                // 0xd8fc
    float field_d900;                                // 0xd900 set to 1.0 when a new party encounter starts
    float field_d904;                                // 0xd904
    char pad_d908[4];                                // 0xd908
    float field_d90c;                                // 0xd90c
    float field_d910;                                // 0xd910
    float field_d914;                                // 0xd914 set to 1.0 when a new party encounter starts
    char pad_d918[4];                                // 0xd918
    rglVec3 camera_position;                         // 0xd91c camera target
    char pad_d92c[0xd930 - 0xd92c];                  // 0xd92c
    unsigned char announce_reinforcements;           // 0xd930 set when the next wave is friendly
    unsigned char announce_enemies;                  // 0xd931 set when the next wave is hostile
    char pad_d932[0xd938 - 0xd932];                  // 0xd932
    std::vector<rglStrategic_entity *> fade_corpses; // 0xd938 corpses waiting to fade out
    rglStable_vector<Fading_out_entity> fading_out_entities; // 0xd950 fade-out slots
    char pad_d988[0xd98c - 0xd988];                          // 0xd988
    int fading_out_counter;                                  // 0xd98c handed out by add_new
    rglStable_vector<Mission_object> mission_objects;        // 0xd990
    char pad_d9c8[0xd9d0 - 0xd9c8];                          // 0xd9c8
    rglAI_mesh ai_mesh;                                      // 0xd9d0 navigation mesh
    rglMesh *ai_mesh_face;                                   // 0xdab0 face mesh built by create_ai_mesh
    rglMesh *ai_mesh_vertex;                                 // 0xdab8
    rglMesh *ai_mesh_edge;                                   // 0xdac0
    rglEntity *edit_marker_entity;                           // 0xdac8
    rglMesh *edit_mesh;                                      // 0xdad0 edit-mode marker quad mesh
    rglEntity *edit_entity;                                  // 0xdad8 edit-mode marker entity
    char pad_dae0[0xdae8 - 0xdae0];                          // 0xdae0
    rglMatrix_frame cam_start;                               // 0xdae8
    rglMatrix_frame cam_target;                              // 0xdb28
    int cam_lerp_timer_type;                                 // 0xdb68
    char pad_db6c[0xdb74 - 0xdb6c];                          // 0xdb6c
    float cam_lerp_duration;                                 // 0xdb74
    int cam_lerp_timer_index;                                // 0xdb78
    char pad_db7c[0xdb80 - 0xdb7c];                          // 0xdb7c
    unsigned long cam_lerp_start_msec;                       // 0xdb80
    char pad_db88[0xdb90 - 0xdb88];                          // 0xdb88
    int cam_lerp_angle;                                      // 0xdb90
    unsigned int cam_color_source;                           // 0xdb94
    unsigned int cam_color_target;                           // 0xdb98
    float cam_color_duration;                                // 0xdb9c
    int cam_color_timer_type;                                // 0xdba0
    char pad_dba4[0xdba8 - 0xdba4];                          // 0xdba4
    unsigned long cam_color_start_msec;                      // 0xdba8
    char pad_dbb0[0xdbcc - 0xdbb0];                          // 0xdbb0
    char blow_suppress;                                      // 0xdbcc no blow damage is computed
    char pad_dbcd[0xdbd0 - 0xdbcd];                          // 0xdbcd
    Player_control_record player_control_records[0x400];     // 0xdbd0
    int m_53bd0;                                             // 0x53bd0
    int m_53bd4;                                             // 0x53bd4
    Player_animation_record player_animation_records[0x400]; // 0x53bd8
    int anim_record_start;                                   // 0x59bd8
    int anim_record_count;                                   // 0x59bdc
    rglString field_59be0;                // 0x59be0 mission string copied to the global title
    char entry_spawned[0x80];             // 0x59c78 per-entry byte: 0 allows an entry spawn
    bool m_59cf8;                         // 0x59cf8
    char pad_59cf9[0x59d00 - 0x59cf9];    // 0x59cf9
    Agent *anim_record_agent;             // 0x59d00
    char pad_59d08[0x59d18 - 0x59d08];    // 0x59d08
    float agent_grid_cell_size;           // 0x59d18
    char pad_59d1c[0x59d28 - 0x59d1c];    // 0x59d1c
    struct Agent_grid_node ***agent_grid; // 0x59d28 [x][y] lists of agents
    unsigned int agent_grid_mask_x;       // 0x59d30
    unsigned int agent_grid_mask_y;       // 0x59d34
    char pad_59d38[0x59d58 - 0x59d38];    // 0x59d38
    Agent_grid_node *free_grid_nodes;     // 0x59d58 recycled grid entries
    int last_key_press;                   // 0x59d60 0..3: the last of the four direction keys clicked

    // The frame the camera should use this instant: while the lerp is running the
    // two stored camera frames are blended with a smoothstep-style curve.
    // WBRE_WIP _ZN7Mission24get_mission_cam_positionEv: body complete and byte-close (same size, same
    // guards, same t = elapsed/100000.0f/duration smoothed by the atanf curve, same twelve
    // (1-t)*cam_start + t*cam_target lerps into the local frame before ortogonalize()); the only byte
    // diffs are the order of the independent lerps, branch polarity (jb vs ja) and the 0.0f comparison
    // source (pxor vs .rodata). EQUIV cannot verify it because the harness seeds only rdi (the hidden
    // sret pointer) for a no-parameter member return, leaving rsi (this) poisoned: both sides stop in
    // block 1, equiv reports insufficient coverage 1/13
    rglMatrix_frame get_mission_cam_position()
    {
        rglMatrix_frame frame;
        if (cam_lerp_timer_type < 0 && cam_lerp_duration > 0.0f)
        {
            const float pi = 3.1415927f;
            float t =
                (float)((long long)rgl_cur_msec[cam_lerp_timer_index] - (long long)cam_lerp_start_msec) /
                100000.0f / cam_lerp_duration;
            if (t > 0.0f)
            {
                float angle = (float)cam_lerp_angle * pi;
                t = atanf((t - 0.5f) * angle) / (atanf(0.5f * angle) + atanf(0.5f * angle)) + 0.5f;
            }
            if (t < 1.0f)
            {
                float a = 1.0f - t;
                rglMatrix_frame m;
                m.rot_s.x = a * cam_start.rot_s.x + t * cam_target.rot_s.x;
                m.rot_s.y = a * cam_start.rot_s.y + t * cam_target.rot_s.y;
                m.rot_s.z = a * cam_start.rot_s.z + t * cam_target.rot_s.z;
                m.rot_f.x = a * cam_start.rot_f.x + t * cam_target.rot_f.x;
                m.rot_f.y = a * cam_start.rot_f.y + t * cam_target.rot_f.y;
                m.rot_f.z = a * cam_start.rot_f.z + t * cam_target.rot_f.z;
                m.rot_u.x = a * cam_start.rot_u.x + t * cam_target.rot_u.x;
                m.rot_u.y = a * cam_start.rot_u.y + t * cam_target.rot_u.y;
                m.rot_u.z = a * cam_start.rot_u.z + t * cam_target.rot_u.z;
                m.o.x = a * cam_start.o.x + t * cam_target.o.x;
                m.o.y = a * cam_start.o.y + t * cam_target.o.y;
                m.o.z = a * cam_start.o.z + t * cam_target.o.z;
                m.ortogonalize();
                frame = m;
            }
            else
            {
                frame = cam_target;
            }
        }
        else
        {
            frame = cam_start;
        }
        return frame;
    }

    // Creates a scene-prop instance of `meta_type` at `frame`. `item_id` and
    // `cur_ammo` describe the item the instance holds, `owner` is the agent it
    // belongs to (-1: nobody) and `lifetime` the seconds it prunes after.
    // Returns the instance number. Not reconstructed: see src/game/mission_object.cpp.
    int add_mission_object(const int &meta_type, const int &item_id, const int &cur_ammo,
                           const rglMatrix_frame &frame, const int &owner, const float &lifetime);

    // WBRE_EQUIV _ZN7Mission14add_item_armorER4ItemPi: target branches to the out-of-line modifier switches while GCC keeps them inline, and uses branches instead of cmov for the negative clamp
    static void add_item_armor(Item &item, int *stats)
    {
        if (item.item_id < 0)
            return;
        stats[0] += item.head_armor();
        stats[1] += item.body_armor();
        stats[2] += item.leg_armor();
    }

    int get_num_instances_of_scene_item(int kind_no)
    {
        int count = 0;
        int i = mission_objects.first();
        while (i < mission_objects.num)
        {
            if (mission_objects[i].meta_type == 2)
                count += (mission_objects[i].sub_kind_no == kind_no);
            i++;
            while (i < mission_objects.num && !mission_objects[i].valid)
                i++;
        }
        return count;
    }

    int get_num_instances_of_scene_prop(int kind_no)
    {
        int count = 0;
        int i = mission_objects.first();
        while (i < mission_objects.num)
        {
            Mission_object &obj = mission_objects[i];
            int meta_type = obj.meta_type;
            if (meta_type == 0 || meta_type == 10)
                count += (obj.sub_kind_no == kind_no);
            i++;
            while (i < mission_objects.num && !mission_objects[i].valid)
                i++;
        }
        return count;
    }

    int get_num_instances_of_scene_spawned_item(int kind_no)
    {
        int count = 0;
        int i = mission_objects.first();
        while (i < mission_objects.num)
        {
            if (mission_objects[i].meta_type == 6)
                count += (mission_objects[i].sub_kind_no == kind_no);
            i++;
            while (i < mission_objects.num && !mission_objects[i].valid)
                i++;
        }
        return count;
    }

    // WBRE_EQUIV _ZN7Mission34get_instance_of_scene_spawned_itemEii: branch polarity (je vs jne) for meta_type comparison, identical logic
    int get_instance_of_scene_spawned_item(int kind_no, int instance_no)
    {
        int i = mission_objects.first();
        int instance_counter = 0;
        while (i < mission_objects.num)
        {
            if (mission_objects[i].meta_type == 6 && mission_objects[i].sub_kind_no == kind_no)
            {
                if (instance_no == instance_counter)
                    return i;
                instance_counter++;
            }
            i++;
            while (i < mission_objects.num && !mission_objects[i].valid)
                i++;
        }
        return -1;
    }

    // WBRE_EQUIV _ZN7Mission26get_instance_of_scene_itemEii: branch polarity (je vs jne) for meta_type comparison, identical logic
    int get_instance_of_scene_item(int kind_no, int instance_no)
    {
        int i = mission_objects.first();
        int instance_counter = 0;
        while (i < mission_objects.num)
        {
            if (mission_objects[i].meta_type == 2 && mission_objects[i].sub_kind_no == kind_no)
            {
                if (instance_no == instance_counter)
                    return i;
                instance_counter++;
            }
            i++;
            while (i < mission_objects.num && !mission_objects[i].valid)
                i++;
        }
        return -1;
    }

    // WBRE_EQUIV _ZN7Mission26get_instance_of_scene_propEii: branch polarity and block ordering differ (target falls through on meta_type match, ours on no-match; 213 vs 205 bytes)
    int get_instance_of_scene_prop(int kind_no, int instance_no)
    {
        int i = mission_objects.first();
        int instance_counter = 0;
        while (i < mission_objects.num)
        {
            Mission_object &obj = mission_objects[i];
            int mt = obj.meta_type;
            if (mt == 0 || mt == 10)
            {
                if (obj.sub_kind_no == kind_no)
                {
                    if (instance_no == instance_counter)
                        return i;
                    instance_counter++;
                }
            }
            i++;
            while (i < mission_objects.num && !mission_objects[i].valid)
                i++;
        }
        return -1;
    }

    // WBRE_EQUIV _ZN7Mission36replace_scene_items_with_scene_propsEii: only callee-saved register assignment differs (r12/r13/r14/r15 roles swapped), identical instructions and control flow
    void replace_scene_items_with_scene_props(int kind_no, int new_kind_no)
    {
        int i = mission_objects.first();
        while (i < mission_objects.num)
        {
            if (mission_objects[i].meta_type == 2 && mission_objects[i].sub_kind_no == kind_no)
            {
                mission_objects[i].sub_kind_no = new_kind_no;
                mission_objects[i].m_1c0 = mob_kinds[new_kind_no].name;
                mission_objects[i].meta_type = 0;
            }
            i++;
            while (i < mission_objects.num && !mission_objects[i].valid)
                i++;
        }
    }

    void replace_scene_props(int kind_no, int new_kind_no)
    {
        int i = mission_objects.first();
        while (i < mission_objects.num)
        {
            if ((mission_objects[i].meta_type == 0 || mission_objects[i].meta_type == 10) &&
                mission_objects[i].m_1c0.same_as(mob_kinds[kind_no].name))
            {
                mission_objects[i].sub_kind_no = new_kind_no;
                mission_objects[i].m_1c0 = mob_kinds[new_kind_no].name;
            }
            i++;
            while (i < mission_objects.num && !mission_objects[i].valid)
                i++;
        }
    }

    // Number of friendly agents normalised against the friendly-team total.
    // WBRE_EQUIV _ZN7Mission24compute_normalized_countEi: the 0.2/2.5 clamps differ only in codegen (ours ucomiss f,0.2 + jb with a CMPNLTSS-based select, target ucomiss 0.2,f + jbe with a CMPNLESS-based select); identical arithmetic and rounding
    int compute_normalized_count(int team_no)
    {
        int total = 0;
        // The per-team counts this reads sit 0xc below the team_counts member.
        const Mission_team_count *counts = (const Mission_team_count *)((const char *)this + 0xcc7c);
        for (int i = 0; i < 8; i++)
            if (team_relations[team_no][i] > 0)
                total += counts[i].count_0;
        if (total == 0)
            return 0;
        if (player_agent_no < 0)
            return 0;
        Agent &agent = agents[(unsigned)player_agent_no];
        int team = agent.team;
        if (team < 0)
            return 0;
        int v = field_d774;
        if (team_relations[team_no][team] < 0)
            v = -field_d774;
        float k = 1.25f + 4.0f * rgl_config.m_at_0x84;
        float f = ((float)v + 15.0f) / 15.0f;
        if (f >= 0.2f)
        {
            if (f > 2.5f)
                f = 2.5f;
        }
        else
            f = 0.2f;
        float x = (1.0f / (f * k)) * (float)total;
        float fl = floorf(x);
        int n = (int)fl;
        if (!(x - fl <= 0.5f))
            n++;
        if (n <= 0)
            n = 1;
        return n;
    }

    // WBRE_EQUIV _ZN7Mission30fix_mission_objects_visibilityEv: GCC merges the meta_type 1/5 compares into one masked compare and hoists the entity pointer load above the m_197f0 test; identical logic and branches
    void fix_mission_objects_visibility()
    {
        if (!rgl_config.edit_mode)
            return;
        if (edit_entity)
        {
            bool visible = false;
            if (cur_game->m_197f0 == 0)
                visible = cur_game->m_19634 != 0;
            edit_entity->f_170 = visible;
        }
        int i = mission_objects.first();
        while (i < mission_objects.num)
        {
            Mission_object &obj = mission_objects[i];
            int meta_type = obj.meta_type;
            if (meta_type == 0 || meta_type == 10)
            {
                if (!(mob_kinds[obj.sub_kind_no].flags_99 & 0x40))
                    goto next;
            }
            else if (meta_type == 1)
            {
            }
            else if (meta_type == 5)
            {
            }
            else
                goto next;
            if (cur_game->m_19634 != 0)
            {
                if (cur_game->m_197f0 == 0)
                    obj.entity->f_170 = 1;
                else
                    obj.entity->f_170 = 0;
            }
            else
                obj.entity->f_170 = 0;
        next:
            i++;
            while (i < mission_objects.num && !mission_objects[i].valid)
                i++;
        }
    }

    // Adds every scene prop's meshes to the scene's shade list. Props of type 4
    // are skipped. For each prop with a scene entity, its own meshes are shaded
    // with the entity's initial frame, and each attached meta mesh's LOD meshes
    // with the meta mesh frame composed onto the entity's initial frame. A mesh
    // is shaded only when its material's shader has flag 0x80 and the material's
    // blend mode is not 0x300.
    // WBRE_EQUIV _ZN7Mission19shade_object_meshesEv: identical logic and shade_mesh calls;
    // the target inlines the whole body with a 0xc8 frame and spills the chunk/element
    // offsets to the stack, recomputing chunks[i>>4] in the inner mesh loops, while GCC
    // keeps the obj pointer and uses operator[] (inlining/codegen only).
    void shade_object_meshes()
    {
        int i = mission_objects.first();
        while (i < mission_objects.num)
        {
            Mission_object &obj = mission_objects[i];
            if (obj.meta_type != 4 && obj.entity)
            {
                rglEntity *entity = obj.entity;
                std::vector<rglMesh *> &meshes = entity->meshes;
                for (size_t k = 0; k < meshes.size(); k++)
                {
                    rglMesh *mesh = meshes[k];
                    rglMaterial *material = mesh->material;
                    if ((material->shader->f_ac & 0x80) && ((material->flags & 0x700) != 0x300))
                        scene->shade_mesh(mesh, entity->initial_frame, 1);
                }

                std::vector<rglMeta_mesh *> &meta_meshes = entity->meta_meshes;
                for (size_t m = 0; m < meta_meshes.size(); m++)
                {
                    rglMeta_mesh *meta = meta_meshes[m];
                    rglMatrix_frame frame = entity->initial_frame.transform_to_parent(meta->frame);
                    for (int lod = 0; lod < meta->num_lods; lod++)
                    {
                        std::vector<rglMesh *> &lod_meshes = meta->lods[lod].meshes;
                        for (size_t k = 0; k < lod_meshes.size(); k++)
                        {
                            rglMesh *mesh = lod_meshes[k];
                            rglMaterial *material = mesh->material;
                            if ((material->shader->f_ac & 0x80) && ((material->flags & 0x700) != 0x300))
                                scene->shade_mesh(mesh, frame, 1);
                        }
                    }
                }
            }
            i++;
            while (i < mission_objects.num && !mission_objects[i].valid)
                i++;
        }
    }

    static bool use_true_random_faces;

    // Paints blood onto the meshes of the agents within reach of `pos` (a
    // 2.25/3.0625/4.84 radius by the wielded weapon) and, while hosting or
    // joining, sends the blood-stain event to the players whose agent is still
    // being created.
    void add_blood_paint(int const &agent_no, int const &other_agent_no, rglVec3 const &pos,
                         rglVec3 const &dir, float const &amount, int const &stain_type);
    void add_corpse_to_fade(Agent *agent, bool a, bool b);
    void delete_agent(int agent_no, bool const &broadcast);
    void issue_order_to_group(const int &agent_no, const int &order);
    void issue_order_to_group_class(const int &team_no, const int &group_class, const int &order);
    void set_player_horse_position_client(int agent_no);
    void set_player_position_client(int agent_no);
    void assign_player_to_agent(int const &player_no, int const &agent_no);
    void update_last_control_record_dt(const float &dt);
    void update_player_control_records();
    int get_gap_distance_from_group_class(const int &team_no, const int &group_class);
    int get_order_from_group_class(const int &team_no, const int &group_class);
    int get_riding_order_from_group_class(const int &team_no, const int &group_class);
    int get_use_only_blunt_weapons_order_from_group_class(const int &team_no, const int &group_class);
    void set_use_only_melee_weapons(const int &team_no, const int &group_class);
    void set_use_only_blunt_weapons(const int &team_no, const int &group_class, const int &use_blunt);
    void set_use_only_ranged_weapons(const int &team_no, const int &group_class);
    void set_hold_fire(const int &team_no, const int &group_class, const int &hold_fire);
    bool check_defend_dir_blocks_attack_dir(const int &defend_dir, const int &attack_dir) const;
    bool check_attack_crush_trough_block(const int &victim_no, const int &attacker_no, const Item &item,
                                         Missile *missile, Blow &blow, Attack_rec &attack);
    bool check_attack_collides_buildings(rglVec3 *, rglCapsule &, rglVec3 &, rglBody_part *&, bool const &);
    float get_swing_power(const int &agent_no, const int &target_agent_no, bool flag) const;
    void multiplayer_callback_write_missile_to_buffer(int missile_no, Network_buffer &buffer);
    int multiplayer_callback_write_agent_to_buffer(int agent_no, Network_buffer &buffer);
    void multiplayer_callback_create_missile_from_buffer(int, Network_buffer &, bool const &, bool const &);
    void multiplayer_callback_create_agent_from_buffer(int, Network_buffer &, bool const &, bool const &);
    void multiplayer_callback_write_mission_object_to_buffer(int, Network_buffer &, bool const &);
    unsigned int add_missile_aux(bool const &, rglVec3 const &, rglVec3 const &, rglVec3 const &,
                                 Item const &, Item const &, int, float, int);
    unsigned int add_missile(bool const &, rglVec3 const &, rglVec3 const &, Item const &, Item const &, int);
    rglParticle_system *add_particle_system_burst(int, rglMatrix_frame const &, int);

    // Attaches the mission's ambient particle systems to the agent's scene
    // entity: the hoof-dust system chosen by the ground/weather state (tinted
    // by the skybox ambient colour) and the three water-splash systems around
    // the agent's feet. Indoors only the splashes are added.
    // WBRE_EQUIV _ZN7Mission20add_particle_systemsER5Agent: identical guards, calls, arguments, offsets, entry skybox loads and float order; the target duplicates the devirtualised entity-call blocks around a 0x98 frame and keeps the skybox multiplies in separate registers, ours keeps a 0x68 frame and one copy of each block - both devirtualise the entity call through the same vtable-slot compare with the same inlined push_back and fallback indirect call
    void add_particle_systems(Agent &agent)
    {
        // skyboxes and module_ini_options carry a different local layout in
        // each TU (see free_sun_flare.cpp and game_party_counts.h), so declare
        // the objects at block scope with the layouts above.
        extern Mission_skybox_ambient *skyboxes;
        extern Mission_module_options module_ini_options;

        // The target loads the skybox colours at entry, before the guards
        // (the volatile fields keep the loads there).
        Mission_skybox_ambient &sky = skyboxes[skybox_no];
        float ambient_x = sky.f_140;
        float ambient_y = sky.f_144;
        float ambient_z = sky.f_148;
        float tint_add_x = sky.f_150;
        float tint_add_y = sky.f_154;
        float tint_add_z = sky.f_158;

        if (!rgl_config.m_at_0x28 && !module_ini_options.particle_flag)
            return;

        if (!(cur_game->sites[scene_no].flags & 1))
        {
            rglVec3 pos;
            pos.x = 0.0f;
            pos.y = 0.0f;
            pos.z = 0.1f;
            int tag_id;
            bool create = true;
            if (field_d8d0 == 4)
                tag_id = 5;
            else if (weather_mode == 0)
            {
                pos.z = 0.4f;
                tag_id = 4;
            }
            else if (weather_mode == 1)
                tag_id = 6;
            else
                create = false; // no hoof dust; the splashes still run (the entry guard
            // guarantees the config flag or the ini flag is set)
            if (create)
            {
                int tag = psys_manager.code_map[tag_id];
                if (tag >= 0) // the target skips the creation when the map has no such definition
                {
                    rglParticle_system *ps = psys_manager.create_particle_system_instance(tag, pos, 0);
                    if (ps)
                    {
                        ((rglStrategic_entity *)agent.input)->add_particle_system(ps);
                        agent.particle_system_958 = ps;
                        float tint_x = tint_add_x + ambient_x * 0.4f;
                        float tint_y = tint_add_y + ambient_y * 0.4f;
                        float tint_z = tint_add_z + ambient_z * 0.4f;
                        ps->f_0x50 *= tint_x;
                        ps->f_0x58 *= tint_x;
                        ps->f_0x60 *= tint_y;
                        ps->f_0x68 *= tint_y;
                        ps->f_0x70 *= tint_z;
                        ps->f_0x78 *= tint_z;
                    }
                }
            }
        }

        rglVec3 pos;
        pos.x = 0.0f;
        pos.y = agent.type == 1 ? 0.65f : 0.15f;
        pos.z = 0.0f;

        int tag = psys_manager.code_map[7];
        rglParticle_system *ps = psys_manager.create_particle_system_instance(tag, pos, 0);
        if (ps)
        {
            *(float *)&ps->m_0x100 = water_level;
            ((rglStrategic_entity *)agent.input)->add_particle_system(ps);
            agent.particle_system_960 = ps;
        }
        tag = psys_manager.code_map[8];
        ps = psys_manager.create_particle_system_instance(tag, pos, 0);
        if (ps)
        {
            *(float *)&ps->m_0x100 = water_level + 0.05f;
            ((rglStrategic_entity *)agent.input)->add_particle_system(ps);
            agent.particle_system_968 = ps;
        }
        pos.y += 0.6f;
        tag = psys_manager.code_map[9];
        ps = psys_manager.create_particle_system_instance(tag, pos, 0);
        if (ps)
        {
            *(float *)&ps->m_0x100 = water_level + 0.06f;
            ((rglStrategic_entity *)agent.input)->add_particle_system(ps);
            agent.particle_system_970 = ps;
        }
    }

    // WBRE_EQUIV _ZN7Mission29copy_mission_objects_to_sceneEv: GCC 5.4 speculatively devirtualizes the per-element destructor in entries.clear() (a vtable[0] compare plus an inlined fast path that calls operator delete / ~rglString directly) while the target emits a bare indirect call per element; the two-pass traversal, push_back growth via _M_emplace_back_aux, deep copy and m_18 update are identical, with the same external calls and memory writes
    // Copies every mission object (m_14 == 0) into the site's scene-entry
    // vector, recording each new index back into the object's m_18. Objects
    // that already referenced a scene entry first have the entry's kind/name
    // synced back into them.
    void copy_mission_objects_to_scene()
    {
        Site &site = cur_game->sites[scene_no];
        // The binary keeps these as std::vector<Mission_object> at Site+0x3d0
        // (game.h declares the member std::vector<Site_entry>; identical 0x2b8
        // element layout and vector representation).
        std::vector<Mission_object> &entries =
            *reinterpret_cast<std::vector<Mission_object> *>(&site.scene_entries);

        int i = mission_objects.first();
        while (i < mission_objects.num)
        {
            Mission_object &obj = mission_objects[i];
            if (obj.m_14 == 0 && obj.m_18 > -1)
            {
                Mission_object &entry = entries[obj.m_18];
                obj.sub_kind_no = entry.sub_kind_no;
                obj.m_1c0 = entry.m_1c0;
            }
            i++;
            while (i < mission_objects.num && !mission_objects[i].valid)
                i++;
        }

        entries.clear();

        i = mission_objects.first();
        while (i < mission_objects.num)
        {
            Mission_object &obj = mission_objects[i];
            if (obj.m_14 == 0)
            {
                entries.push_back(obj);
                obj.m_18 = (int)entries.size() - 1;
            }
            i++;
            while (i < mission_objects.num && !mission_objects[i].valid)
                i++;
        }
    }

    void create_ai_mesh();
    // Builds the four invisible border wall quads around the mission bounds
    // and adds them to the scene as physics bodies.
    void create_havok_borders();
    // Builds the editor's marker entities (the AI-mesh visualisation entity
    // and the water-level quad marking the edited entity) and shows the mouse.
    void enter_edit_mode();

    static void add_troop_or_horse_to_scene(rglScene *, int, int, rglMatrix_frame const &, int const &,
                                            int const &, rglMeta_mesh **, int, int, int *);
    static void add_troop_or_horse_to_cur_tableau(int, int, rglMatrix_frame const &, int const &,
                                                  int const &);

    bool is_enemy(const int &a, const int &b) const;
    static void equip_agent_entity(rglStrategic_entity *, int const &, int const &, int const &, Item const &,
                                   rglMeta_mesh **, int *, Item const *, int const &, int const &);
    static void equip_agent_entity_weapons(rglStrategic_entity *, int, int, rglMeta_mesh **, unsigned int &,
                                           Item const *, int);
    void display_order_message(int const &team_no, int const &order, int const &agent_no, int const &value);
    float register_blow_to_agent(int const &, int const &, Blow &);
    static void agent_update_weapon_meshes(rglStrategic_entity *, Item const *, rglMeta_mesh **);
    int get_hold_fire_order_from_group_class(const int &team_no, const int &group_class);
    bool is_there_a_listening_group_class_whose_fire_order_is_fire_at_will();
    bool is_friend(const int &a, const int &b) const;
    void store_last_key_press();
    void clear_mission_physics();
    void clear_agent_actions();
    bool check_scene_prop_instance_has_someone_on_it(const int &instance_no);
    bool check_scene_prop_instance_has_agent_on_it(const int &instance_no, const int &agent_no);

    void add_new_player_animation_record(int, const int &, const int &);
    void calculate_region_counts(float *counts);

    void get_entry_troop(int entry_no, int &o1, int &o2, int &troop, int &o4, int &o5, int &o6);
    void refresh_site_point(int site_point);
    // Spawns the agent of every active multiplayer player that has none yet, at
    // the mission template spawn entry the server picked for them.
    void check_create_multiplayer_agents();
    // Fades out every corpse stacked on a moving entity (or every one of them
    // once more than rgl_config.m_at_0x40 are waiting).
    void check_corpse_movements();

    // Spawns the mission template's entry troops while their site points still
    // have spawns left (or, for flagged entries, while the site area holds
    // agents), at most 100 passes and stopping after a pass that spawns nothing.
    // WBRE_EQUIV _ZN7Mission12tick_entriesEv: GCC 5.4 keeps the entry pointer and the
    // site-point frame base in registers across the loop and rotates the second-condition
    // test to the bottom (589 vs 637 bytes); identical spawns, counters and call arguments
    void tick_entries()
    {
        Mission_template &mt = mission_templates[mission_template_no];
        int ticks = 0;
        while (mt.num_entries > 0)
        {
            Mission_entry *entries = (Mission_entry *)mt.entries;
            bool spawned_this_pass = true;
            int i = 0;
            while (i < mt.num_entries)
            {
                Mission_entry &entry = entries[i];
                bool go = false;
                if (entry.flags & 0x10)
                {
                    const Site_map_entry &area = *(
                        const Site_map_entry *)((const char *)&cur_game->sites[scene_no] + 0x3e8 + i * 0xf8);
                    go = ((((area.f_48 - area.f_28) >> 3) - 1) * 0x80 + ((area.f_30 - area.f_38) >> 2) +
                          ((area.f_20 - area.f_10) >> 2)) != 0;
                }
                if (!go)
                    go = entry.remaining > 0 && entry_spawned[i] == 0;
                if (go)
                {
                    int o1, o2, troop, o4, o5, o6;
                    get_entry_troop(i, o1, o2, troop, o4, o5, o6);
                    if (troop >= 0)
                    {
                        int face = (int)cur_game->troop_kinds[troop].flags & 0xf;
                        const Site_point_frame *frame =
                            (const Site_point_frame *)((const char *)this + 0xb10) + entry.site_point;
                        int id = add_agent(reinterpret_cast<rglMatrix_frame const &>(*frame),
                                           entry.site_point, troop, o1, o2, o4, o5, o6, face, entry.field_8,
                                           entry.field_20, entry.field_24, entry.items, -1, -1);
                        if (id >= 0)
                            agents[id].mission_entry_no = i;
                        entry.remaining--;
                        entry.spawned++;
                        refresh_site_point(entry.site_point);
                        spawned_this_pass = false;
                    }
                }
                i++;
            }
            ticks++;
            if (ticks > 99 || spawned_this_pass)
                break;
        }
    }

    // WBRE_EQUIV _ZN7Mission18add_reinforcementsEii: the target (two merged TUs) keeps the entry
    // pointer in rbp and re-reads its flags for the amount and the announcement, and lays the
    // announcement chain out after the amount; ours reads the flags once and hoists the chain's
    // tests above the amount block (1355 vs 1315 bytes); identical stores, arithmetic and branches
    // Adds the amount packed into the low 28 bits of `bits` to the mission
    // template entry `entry_no` (refreshing its site-point frame from the
    // stored one), optionally scaling it by the battle advantage, and records
    // whether the wave it announces is friendly or hostile.
    void add_reinforcements(int entry_no, int bits)
    {
        Mission_template &mt = mission_templates[mission_template_no];
        if (entry_no < 0 || entry_no >= mt.num_entries)
        {
            rgl_window_manager.post_message_line(rglString("Invalid entry no for add_reinforcements"), -1,
                                                 false);
            return;
        }
        Mission_entry &entry = ((Mission_entry *)mt.entries)[entry_no];
        char *frame = (char *)this + 0xb10 + (long)entry.site_point * 0x138;
        memcpy(frame, frame + 0x40, 0x40);
        *(int *)(frame + 0xc0) = 0;
        *(int *)(frame + 0xc4) = 0;
        int amount = 0;
        int flags = entry.flags;
        int mask = bits & 0xfffffff;
        if (mask != 0)
        {
            if ((flags & 0x2000004) != 0)
                amount = mask;
            else if (flags & 8)
                amount = 1;
            else if (flags & 0x10)
            {
                const Site_map_entry &area =
                    *(const Site_map_entry *)((const char *)&cur_game->sites[scene_no] + 0x3e8 +
                                              entry_no * 0xf8);
                amount = (((area.f_48 - area.f_28) >> 3) - 1) * 0x80 + ((area.f_30 - area.f_38) >> 2) +
                         ((area.f_20 - area.f_10) >> 2);
            }
            else
            {
                int a = flags & 0x40;
                int b = flags & 0x80;
                int v;
                if ((flags & 1) != 0 || (a != 0 && field_cc70 == 1) || (b != 0 && field_cc70 == 0) ||
                    (field_cc70 == 2 && a != 0 && field_cc74 == 0) ||
                    (field_cc70 == 2 && b != 0 && field_cc74 == 1))
                    v = -field_d774;
                else
                    v = field_d774;
                float k = 1.25f + 4.0f * rgl_config.m_at_0x84;
                float f = ((float)v + 15.0f) / 15.0f;
                if (f >= 0.2f)
                {
                    if (f > 2.5f)
                        f = 2.5f;
                }
                else
                    f = 0.2f;
                float x = (f * k) * (float)mask;
                float fl = floorf(x);
                int n = (int)fl;
                amount = n;
                if (!(x - fl <= 0.5f))
                    amount++;
                if (amount <= 0)
                    amount = 1;
            }
            if ((bits & 0x20000000) != 0)
            {
                float f = ((float)(vc_rand() % 15817) / 15817.0f * 0.8f + 0.6f) * (float)amount;
                float fl = floorf(f);
                int n = (int)fl;
                amount = n;
                if (!(f - fl <= 0.5f))
                    amount++;
            }
            entry.remaining += amount;
            entry_spawned[entry_no] = 0;
        }
        int a = flags & 0x40;
        int b = flags & 0x80;
        if (flags & 1)
            announce_enemies = 1;
        else if (flags & 2)
            announce_reinforcements = 1;
        else if ((a == 0 && b == 0) || (a != 0 && field_cc70 == 0) || (b != 0 && field_cc70 == 1))
            announce_reinforcements = 1;
        else if ((a != 0 && field_cc70 == 1) || (b != 0 && field_cc70 == 0))
            announce_enemies = 1;
        else if ((a != 0 && field_cc74 == 1) || (b != 0 && field_cc74 == 0))
            announce_reinforcements = 1;
        else if ((a != 0 && field_cc74 == 0) || (b != 0 && field_cc74 == 1))
            announce_enemies = 1;
    }

    // WBRE_WIP _ZN7Mission13get_equipmentEiiiiPibRb: fails fuzz --runs 1500 --seed 0x9e3779b97f4a7c15 (run #82): stop mismatch: target=steps vs ours=pages; was EQUIV: target calls Troop::can_put_item_into_equipment_slot out of line, but in the standalone header TU GCC 5.4 inlines it (~400B larger); identical control flow and logic
    // Returns the packed (item id | amount << 32) that the given troop would
    // carry in `slot`: when `slot_mask` has the slot's bit (or the slot is the
    // companion-horse slot and the troop's current mount is a companion item),
    // picks the first equippable candidate from `item_ids` (optionally clearing
    // it) and reports its quantity; otherwise reports the troop's current
    // equipment pair for the slot and sets `found`.
    static long long get_equipment(int troop_no, int slot, int slot_mask, int num_items, int *item_ids,
                                   bool clear_item, bool &found)
    {
        found = false;
        unsigned int slot_bit = (unsigned int)_rgl_two_to_the_power_table[slot];
        if (!(slot_mask & slot_bit))
        {
            bool collect = false;
            if ((slot_mask & 0x200) != 0 && (slot_bit & 0x10) != 0)
            {
                int cur_id = cur_game->troop_kinds[troop_no].f_1008[slot].item_id;
                collect = cur_id >= 0 && ((item_kinds[cur_id].properties >> 31) & 1) != 0;
            }
            if (!collect)
            {
                Troop_kind &tk = cur_game->troop_kinds[troop_no];
                found = true;
                return (unsigned int)tk.f_1008[slot].item_id |
                       ((long long)(unsigned int)tk.f_1008[slot].amount << 32);
            }
        }
        int result = -1;
        unsigned int amount = 0;
        if (num_items > 0)
        {
            Troop &troop = (Troop &)cur_game->troop_kinds[troop_no];
            int i = 0;
            do
            {
                int id = item_ids[i];
                Item item;
                item.cur_ammo = 0;
                item.item_id = id;
                if (id < 0 || !troop.can_put_item_into_equipment_slot(item, slot))
                {
                    result = -1;
                }
                else
                {
                    result = id;
                    amount = 0;
                    if (id > 0)
                    {
                        const Item_kind &kind = item_kinds[id];
                        unsigned int type = (unsigned char)kind.properties;
                        if (((type - 5) & 0xfffffffb) > 1 && (type - 0x10) > 2 && type <= 0x13 &&
                            ((0x80082u >> type) & 1) != 0)
                        {
                            int hit_points = kind.hit_points;
                            if (hit_points == 0)
                            {
                                if (type == 1)
                                    hit_points = 100;
                            }
                            else if (hit_points < 1)
                                hit_points = 1;
                            amount = (unsigned int)hit_points;
                        }
                    }
                    if (clear_item)
                        item_ids[i] = -1;
                }
                i++;
            } while (i < num_items && result == -1);
        }
        return (unsigned int)result | ((long long)amount << 32);
    }

    // Id of the agent playing the given troop (the last valid match, -1 none).
    int add_agent(rglMatrix_frame const &, int, int, int, int, int, int const &, int, int const &, int, int,
                  int, int *, int, int);

    // The out-of-line worker behind add_agent: the same arguments plus the
    // carried item, a spare (empty) item and the rider agent number.
    int add_agent_aux(rglMatrix_frame const &, int, int, int, int, int, int const &, int, int const &, int,
                      int, int, int *, int, int, Item &, Item const &, int);

    // WBRE_EQUIV _ZN7Mission11spawn_troopEi: GCC hoists the cur_game/troop_kinds loads above the -1 fill loop (the target keeps them after it and loop-aligns it with a nop, 206 vs 211 bytes); identical stores, seed update and call arguments
    // Adds one agent of `troop_no` at the mission's spawn frame: no group, no
    // horse, a fresh random appearance seed and no equipment overrides.
    void spawn_troop(int troop_no)
    {
        int group_no = 0;
        int face = (unsigned int)cur_game->troop_kinds[troop_no].flags & 0xf;
        int item_ids[10];
        int *item = item_ids;
        int *item_end = item_ids + 10;
        while (item != item_end)
            *item++ = -1;
        vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
        add_agent(cur_game->spawn_frame, -1, troop_no, -1, -1, 0, group_no, (vc_rand_seed >> 0x10) & 0x7fff,
                  face, 0, 0, 0, item_ids, -1, -1);
    }

    int get_agent_id_of_troop(int troop)
    {
        int result = -1;
        int i = 0;
        while (i < agents.num && !agents[i].valid)
            i++;
        for (; i < agents.num;)
        {
            if (agents[i].troop_no == troop)
                result = i;
            i++;
            while (i < agents.num && !agents[i].valid)
                i++;
        }
        return result;
    }

    // WBRE_EQUIV _ZN7Mission35shift_party_member_with_instance_noEPA32_iiiii: register allocation differs (target r12 for troop sign-extended, ours ebp zero-extended then sign-extended; shift loop scheduling; 219 vs 239 bytes), identical search/shift/random logic
    // Shifts the member at `troop`'s instance_no slot left, fills the tail
    // with a random value; when flag is set and the troop is not full, puts
    // instance_no at the end.
    void shift_party_member_with_instance_no(int (*members)[32], int party_id, int troop, int instance_no,
                                             int flag)
    {
        Party &party = cur_game->parties[party_id];
        if (troop >= 32)
            return;
        int count = party.stacks[troop].cur;
        if (count <= 0)
            return;
        int *arr = members[troop];
        int i = 0;
        while (arr[i] != instance_no)
        {
            i++;
            if (count <= i)
                return;
        }
        if (i < 31)
        {
            do
            {
                arr[i] = arr[i + 1];
                i++;
            } while (i != 31);
        }
        vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
        arr[31] = (vc_rand_seed >> 0x10) & 0x7fff;
        if (flag != 0)
        {
            count = party.stacks[troop].cur;
            if (count < 32)
                arr[count - 1] = instance_no;
        }
    }

    // WBRE_EQUIV _ZN7Mission21get_mission_cam_colorEv: channel-blend register allocation and instruction scheduling differ; identical logic
    unsigned int get_mission_cam_color()
    {
        if (!(cam_color_duration > 0.0f))
            return cam_color_source;
        float t = ((float)(long)(rgl_cur_msec[cam_color_timer_type] - cam_color_start_msec) / 100000.0f) /
                  cam_color_duration;
        if (!(t >= 1.0f))
        {
            unsigned int target = cam_color_target;
            unsigned int source = cam_color_source;
            float inv = 1.0f - t;
            unsigned int result =
                (unsigned int)((float)(source >> 8 & 0xff) * inv + (float)(target >> 8 & 0xff) * t) << 8;
            result |= (unsigned int)((float)(source & 0xff) * inv + (float)(target & 0xff) * t);
            result |= (int)((float)(source >> 16 & 0xff) * inv + (float)(target >> 16 & 0xff) * t) << 16;
            result |= (int)((float)(source >> 24) * inv + (float)(target >> 24) * t) << 24;
            return result;
        }
        cam_color_duration = 0.0f;
        cam_color_source = cam_color_target;
        return cam_color_target;
    }

    // Whether the agent can kick: false when it wields a melee/throwing-kind
    // item while its second action slot plays one of the kick-occupied
    // animations or it belongs to a special class, when the hands' action ids
    // carry the "occupied" low-bit pattern, or while the last kick is still
    // too recent; a weapon in the off hand then also needs field_90d8 > 0.2.
    // WBRE_EQUIV _ZNK7Mission10kick_clearEi: GCC 5.4 folds the 25-value state set into a magic-bitmask test (lea/shr/and) and reorders the checks past the 0x80c/0x83c guards; target keeps a descending compare chain (575B vs 327B)
    bool kick_clear(int agent_id) const
    {
        const Agent &agent = const_cast<Mission *>(this)->agents[agent_id];
        Item wield_item = agent.get_weapon_item(0);
        if (wield_item.item_id >= 0 &&
            (wield_item.type() == 8 || wield_item.type() == 9 || wield_item.type() == 10 ||
             wield_item.type() == 16 || wield_item.type() == 17))
        {
            int state = agent.action_slot[1].state;
            if ((state >= 0xc9 && state <= 0x132 && (state - 0xc9) % 5 == 0) ||
                (state == 0x1df || state == 0x1e5 || state == 0x1ea))
                return false;
            if (agent.agent_class)
                return false;
        }
        if ((agent.action_slot[0].action_id & 0xfff) > 0x1d)
            return false;
        if ((agent.action_slot[1].action_id & 0xfff) > 0x1d)
            return false;
        if ((float)(long)(rgl_cur_msec[agent.field_9310] - agent.field_9318) / 100000.0f > 0.0f)
        {
            if (agent.get_weapon_item_ref(1))
                return 0.2f > agent.field_90d8;
            return true;
        }
        return false;
    }

    int get_base_action(int action_no) const;
    bool check_defend_action_blocks_dir(int action_no, int dir) const;

    void delete_mission_object(int instance_no, bool const &broadcast);
    bool agent_equip_dropped_item(int const &agent_no, Item const &item);

    // Starts a new party-encounter mission: stores the encounter parameters,
    // collects the parties attached to the two encounter parties and to the
    // player's party, resets the mission's stable vectors, team orders,
    // camera, flora and sound state, and copies the player troop's item
    // backup slots when running single-player.
    // WBRE_EQUIV _ZN7Mission33start_new_party_encounter_missionEiiiiPiii: identical statements, offsets and memory effects; the target keeps get_all_attached_parties_aux and vector<int>::push_back's rvalue _M_emplace_back_aux<int> as out-of-line calls while standalone GCC 5.4 inlines the recursive aux and the lvalue fast path, and it lays the reset blocks out with different register allocation (1884B vs 1719B). noinline matches the original's out-of-line layout: Multiplayer_server_window::check calls it out of line, and inlining the body there changes that function's fuzz behavior under wild states.
    __attribute__((noinline)) void start_new_party_encounter_mission(int a, int b, int c, int d, int *e,
                                                                     int f, int g)
    {
        mission_template_no = a;
        field_d774 = d;
        scene_no = b;
        field_c860 = c;
        attached_counts[0] = 0;
        attached_counts[1] = 0;
        field_cc70 = f;
        if (e[0] >= 0)
            cur_game->get_all_attached_parties_aux(e[0], attached_parties[0], attached_counts[0]);
        if (e[1] >= 0)
        {
            attached_counts[1] = 0;
            cur_game->get_all_attached_parties_aux(e[1], attached_parties[1], attached_counts[1]);
        }
        field_cc74 = g;
        int slot = 1 - g;
        cur_game->get_all_attached_parties_aux(cur_game->main_party, attached_parties[slot],
                                               attached_counts[slot]);
        field_cda8 = 0;
        // Reset the mission-object stable vector: free every allocated slot
        // and recycle its id.
        if (mission_objects.free_ids.size() != 0)
            mission_objects.free_ids.clear();
        for (int i = 0; i < mission_objects.num_allocated; i++)
        {
            mission_objects.chunks[i >> 4][i & 15].valid = 0;
            mission_objects.free_ids.push_back(i);
        }
        *(int *)((char *)&mission_objects + 0x38) = 0;
        *(int *)((char *)&mission_objects + 0x3c) = 0;
        mission_objects.num = 0;
        // The same for the fade-out slots.
        if (fading_out_entities.free_ids.size() != 0)
            fading_out_entities.free_ids.clear();
        for (int i = 0; i < fading_out_entities.num_allocated; i++)
        {
            fading_out_entities.chunks[i >> 4][i & 15].valid = 0;
            fading_out_entities.free_ids.push_back(i);
        }
        *(int *)((char *)&fading_out_entities + 0x38) = 0;
        *(int *)((char *)&fading_out_entities + 0x3c) = 0;
        fading_out_entities.num = 0;
        field_d77c = mission_templates[mission_template_no].flags;
        field_d7a8 = 0;
        no_agent_sounds = true;
        cur_game->field_14468 = -1;
        cur_game->field_1446c = -1;
        cur_game->field_14470 = 0;
        cur_game->field_14474 = 0;
        cur_game->field_14484 = 0;
        cur_game->field_14485 = 0;
        field_d8e8 = -1;
        player_agent_no = -1;
        field_d4 = -1;
        field_4c0 = 0;
        // Team relations: team 7 is neutral to everyone; the other teams are
        // enemies (-1) except towards their own team (1).
        char *rel = (char *)this + 0xc648;
        for (int i = 0; i < 8; i++, rel += 0x40)
        {
            *(int *)rel = i;
            int *row = (int *)(rel + 4);
            for (int j = 0; j < 8; j++)
                row[j] = (j == 7 || i == 7) ? 0 : (j == i ? 1 : -1);
            *(long long *)(rel + 0x30) = *(long long *)(rel + 0x28);
        }
        for (int i = 0; i < 251; i++)
            init_team_groups((char *)&teams + 8 + (long)i * 0x20, i);
        // Reset the camera frame backup to the identity frame at the origin.
        float *frame = (float *)((char *)this + 0xd8ec);
        frame[0] = 1.0f;
        frame[1] = 0.0f;
        frame[2] = 0.0f;
        frame[4] = 0.0f;
        frame[5] = 1.0f;
        frame[6] = 0.0f;
        frame[8] = 0.0f;
        frame[9] = 0.0f;
        frame[10] = 1.0f;
        camera_position.x = 0.0f;
        camera_position.y = 0.0f;
        camera_position.z = 0.0f;
        // Reset the tails of the 15 flora slots and the shadow-grid blocks
        // that follow them. Raw offsets into terrain_gen (the original
        // Terrain_generator layout): including terrain_generator.h here would
        // leak the inline rglSkeleton::setup_frames definition into every
        // Mission includer and change their codegen.
        char *tg = (char *)&terrain_gen;
        for (int i = 0; i < 15; i++)
        {
            char *slot_tail = tg + 0x18 + i * 0xc0 + 0x98;
            *(int *)slot_tail = 0;
            *(int *)(slot_tail + 4) = 0;
            *(int *)(slot_tail + 8) = 0;
            *(long long *)(slot_tail + 0x10) = 0;
            *(long long *)(slot_tail + 0x18) = 0;
            *(float *)(slot_tail + 0x20) = 1.0f;
            long long *grid = (long long *)(tg + 0xfb7458 + (long)i * 0xc8);
            for (int j = 0; j < 25; j++)
                grid[j] = 0;
        }
        // The shadow grid's first five rows.
        long long *rows = (long long *)(tg + 0xfb7390);
        for (int i = 0; i < 25; i++)
            rows[i] = 0;
        // Reset the four placed-flora sets (m_count, m_at_0x14) and the two
        // trailing counters.
        *(int *)(tg + 0xf929e8) = 0;
        *(int *)(tg + 0xf929e8 + 0x14) = 0;
        *(int *)(tg + 0xf921b8) = 0;
        *(int *)(tg + 0xf921b8 + 0x14) = 0;
        *(int *)(tg + 0xf925d0) = 0;
        *(int *)(tg + 0xf925d0 + 0x14) = 0;
        *(int *)(tg + 0xf92e00) = 0;
        *(int *)(tg + 0xf92e00 + 0x14) = 0;
        *(int *)(tg + 0xfb72ac) = 0;
        *(int *)(tg + 0xfb72b0) = 0;
        rgl_sound_manager.stop_all_sounds(false);
        void **ceb0 = (void **)field_ceb0_ptrs;
        if (ceb0[1] != ceb0[0])
            ceb0[1] = ceb0[0];
        announce_reinforcements = 0;
        announce_enemies = 0;
        field_59be0 = "";
        last_key_press = 0;
        if (basic_game.mode == 0 && ((field_d77c >> 16) & 1))
        {
            const char *troop =
                (const char *)cur_game->troop_kinds + (long long)cur_game->player_troop * 0x1070;
            for (int i = 0; i < 96; i++)
            {
                if (i < 10)
                    extra_item_slots[i] = *(Item *)(troop + 0x1008 + i * 8);
                item_slots[i] = *(Item *)(troop + 0x2f0 + i * 8);
            }
        }
    }
    void setup_battle_scene();

    void tick(float dt, bool);

    // True for the stackable ammunition types (arrows, bolts, thrown and bullets).
    static bool is_ammunition(int type)
    {
        return type == 5 || type == 6 || type == 10 || type == 18;
    }

    // Replaces the backup copy of `old_item` held in `items` by `new_item`;
    // ammunition also carries its remaining quantity.
    static bool replace_backup_equipment(Item *items, int count, const Item &old_item, const Item &new_item)
    {
        for (int i = 0; i < count; i++)
        {
            Item &slot = items[i];
            if (slot.item_id != old_item.item_id)
                continue;
            if (old_item.item_id >= 0 && slot.kind != old_item.kind)
                continue;
            bool ammunition = is_ammunition((unsigned char)item_kinds[old_item.item_id].properties);
            if (ammunition && slot.b0 != old_item.b0)
                continue;
            slot.item_id = new_item.item_id;
            slot.set_modifier(new_item.item_id >= 0 ? (int)new_item.kind : 0);
            if (ammunition)
                slot.b0 = new_item.b0;
            return true;
        }
        return false;
    }

    // Swaps the backup copy of `old_item` for `new_item` (an agent's item whose
    // modifier has just changed). Only the extra slots and then the item slots
    // are searched.
    // WBRE_EQUIV _ZN7Mission23update_backup_equipmentERK4ItemS2_: the guard tests byte 0xd77e (bit 16 of field_d77c), and the two array searches are identical; GCC inlines replace_backup_equipment as one hoisted-type-test loop pair while the target duplicates the type test around the out-of-line set_modifier call and keeps the slot pointer in a register (codegen only)
    void update_backup_equipment(const Item &old_item, const Item &new_item)
    {
        if (!((field_d77c >> 16) & 1))
            return;
        if (replace_backup_equipment(extra_item_slots, 10, old_item, new_item))
            return;
        replace_backup_equipment(item_slots, 96, old_item, new_item);
    }

    __attribute__((noinline)) void reset_first_third_person_view()
    {
        if (player_agent_no < 0)
            return;
        agents[player_agent_no].update_weapon_meshes();
        if (cur_game->field_14174 != 0)
            agents[player_agent_no].hide_head();
        else
            agents[player_agent_no].show_head();
    }
};

extern Mission *cur_mission;

#ifndef WBRE_NO_MISSION_DELETE_OBJECT_DEF
struct MPL_event
{
    MPL_event();
    long long pad[0x228 / 8];
};

// The network manager's members live past the two methods every TU needs here:
// two rglStrings (0x180, 0x218, 0x310), four heap buffers (0x110, 0x128, 0x2b0,
// 0x2d0) and two pthread mutexes (0x68, 0xa0). The destructor releases them in
// reverse order of construction.
struct Network_manager
{
    unsigned int field_0; // 0x000 1 or less: not hosting/joining a multiplayer session

    inline ~Network_manager()
    {
        char *self = reinterpret_cast<char *>(this);
        reinterpret_cast<rglString *>(self + 0x310)->~rglString();
        if (*reinterpret_cast<void **>(self + 0x2d0))
            operator delete(*reinterpret_cast<void **>(self + 0x2d0));
        if (*reinterpret_cast<void **>(self + 0x2b0))
            operator delete(*reinterpret_cast<void **>(self + 0x2b0));
        reinterpret_cast<rglString *>(self + 0x218)->~rglString();
        reinterpret_cast<rglString *>(self + 0x180)->~rglString();
        if (*reinterpret_cast<void **>(self + 0x128))
            operator delete(*reinterpret_cast<void **>(self + 0x128));
        if (*reinterpret_cast<void **>(self + 0x110))
            operator delete(*reinterpret_cast<void **>(self + 0x110));
        pthread_mutex_destroy(reinterpret_cast<pthread_mutex_t *>(self + 0xa0));
        pthread_mutex_destroy(reinterpret_cast<pthread_mutex_t *>(self + 0x68));
    }

    void get_make_sound_event(MPL_event &e, int const &a, int const &b, rglVec3 const &v, float const &f,
                              int const &g);
    void get_make_voice_event(MPL_event &e, int const &a, int const &b, int const &c, rglVec3 const &v,
                              float const &f, int const &g);
    void get_make_module_sound_event(MPL_event &e, int const &a, int const &b, int const &c, rglVec3 const &v,
                                     float const &f, int const &g);
    void get_delete_mission_object_event(MPL_event &e, int const &param);
    void get_delete_agent_event(MPL_event &e, int const &param);
    void ensure_client_table_size(int const &table, int const &size);
    void disconnect();
    bool network_thread_active();
    bool start_server();
};

extern Network_manager network_manager;

struct Server_network
{
    void reset();
    void broadcast_event_to_players_on_map(MPL_event const &event);
    void reset_table_data_to_default(int const &table, int const &index);
    void process_team_change_event(int const &player_no, int const &team_no);
};

// Removes the mission object from the scene (and, when hosting, tells the
// clients still on the map), frees its id and shrinks the live range when it
// was the last one.
// WBRE_EQUIV _ZN7Mission21delete_mission_objectEiRKb: gate's -fkeep-inline-functions leaves the rvalue push_back out of line (aux<int> vs our inlined lvalue fast path with aux<int const&>); identical state
inline void Mission::delete_mission_object(int instance_no, bool const &broadcast)
{
    Mission_object &obj = mission_objects[instance_no];
    if (obj.entity)
    {
        scene->do_remove(obj.entity->m_index);
        mission_objects[instance_no].entity = 0;
    }
    if ((unsigned)(basic_game.mode - 2) <= 1 && broadcast)
    {
        MPL_event event;
        network_manager.get_delete_mission_object_event(event, instance_no);
        ((Server_network *)((char *)&network_manager + 0xf0))->broadcast_event_to_players_on_map(event);
    }
    int id = instance_no;
    mission_objects[id].valid = 0;
    mission_objects.free_ids.push_back(id);
    if (mission_objects.num - 1 == id)
    {
        int i = mission_objects.num_allocated - 1;
        mission_objects.num = 0;
        for (; i >= 0; i--)
        {
            if (mission_objects.chunks[i >> 4][i & 15].valid)
            {
                mission_objects.num = i + 1;
                break;
            }
        }
    }
}
// Removes an agent from the mission, its physics world and agent grid, tells
// the network peers, and recycles its stable-vector id.
// WBRE_EQUIV _ZN7Mission12delete_agentEiRKb: same guards, calls, offsets and writes; the agent slot is re-derived from agent_no after each call in both, but GCC 5.4 keeps it in a callee-saved register (1159B vs 1180B) and lays out the grid unlink, the proxy refcount CAS and the free_ids push_back as separate cold blocks
inline void Mission::delete_agent(int agent_no, bool const &broadcast)
{
    Agent *agent = &agents[agent_no];
    if (agent->input)
    {
        add_corpse_to_fade(agent, false, false);
        agent = &agents[agent_no];
    }
    if (agent->physics_entity && rgl_physics_manager.f_30)
    {
        hkpPhantom *phantom = ((hkpCharacterProxy *)agent->physics_entity)->getShapePhantom();
        rgl_physics_manager.remove_phantom(phantom);
        char *proxy = (char *)agent->physics_entity;
        if (*(unsigned short *)(proxy + 0xa))
        {
            unsigned int *count = (unsigned int *)(proxy + 8);
            unsigned int cur;
            unsigned int next;
            do
            {
                cur = *count;
                next = (cur & 0xffff0000u) | ((cur - 1) & 0xffffu);
            } while (__sync_val_compare_and_swap(count, cur, next) != cur);
            if (((cur - 1) & 0xffffu) == 0)
            {
                // The refcount-zero release is a virtual call through the proxy's
                // vtable (slot 4), not a call of the pointer stored at +0x20.
                typedef void (*release_fn)(void *);
                void **vtable = *(void ***)proxy;
                ((release_fn)vtable[4])(proxy);
            }
        }
        agents[agent_no].physics_entity = 0;
        agent = &agents[agent_no];
    }

    Agent_grid_node *node = agent->grid_node;
    if (node)
    {
        Agent_grid_node **slot = &agent_grid[agent->grid_x][agent->grid_y];
        bool found = false;
        Agent_grid_node *cur = *slot;
        if (cur == node)
        {
            *slot = node->next;
            found = true;
        }
        else
        {
            while (cur && cur->next != node)
                cur = cur->next;
            if (cur && cur->next == node)
            {
                cur->next = node->next;
                found = true;
            }
        }
        if (found)
        {
            node->next = free_grid_nodes;
            free_grid_nodes = node;
        }
        agent->grid_y = 0;
        agent->grid_x = 0;
        agent->grid_node = 0;
    }

    if ((unsigned)(basic_game.mode - 2) <= 1 && broadcast)
    {
        MPL_event event;
        network_manager.get_delete_agent_event(event, agent_no);
        ((Server_network *)((char *)&network_manager + 0xf0))->broadcast_event_to_players_on_map(event);
    }
    if ((unsigned)(basic_game.mode - 2) <= 1)
    {
        for (int i = 0; i < basic_game.server_table_widths[0]; i++)
        {
            int table = 0;
            int index = agent_no * basic_game.server_table_widths[0] + i;
            ((Server_network *)((char *)&network_manager + 0xf0))->reset_table_data_to_default(table, index);
        }
    }
    else if (basic_game.mode == 1)
    {
        int table = 0;
        int index = agents.num * basic_game.server_table_widths[0];
        network_manager.ensure_client_table_size(table, index);
        for (int i = 0; i < basic_game.server_table_widths[0]; i++)
        {
            table = 0;
            index = agent_no * basic_game.server_table_widths[0] + i;
            ((Client_network *)((char *)&network_manager + 0x170))->reset_table_data_to_default(table, index);
        }
    }

    agent = &agents[agent_no];
    int player_no = agent->player_no;
    if (player_no >= 0)
    {
        char *player = (char *)&multiplayer_data + 0x158 + (long long)player_no * 0x103c8;
        if (*(int *)(player + 0xf384) == agent_no)
        {
            *(int *)(player + 0xf384) = -1;
            *(char *)(player + 0xf388) = 0;
        }
    }

    int id = agent_no;
    agent->valid = 0;
    agents.free_ids.push_back(id);
    if (agents.num - 1 == id)
    {
        agents.num = 0;
        for (int i = agents.num_allocated - 1; i >= 0; i--)
        {
            if (agents[i].valid)
            {
                agents.num = i + 1;
                break;
            }
        }
    }
    if (player_agent_no == agent_no)
    {
        player_agent_no = -1;
        m_53bd0 = 0;
        m_53bd4 = 0;
        anim_record_start = 0;
        anim_record_count = 0;
    }
}

#endif

#endif
