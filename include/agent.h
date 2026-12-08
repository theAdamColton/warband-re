// Reconstructed Agent class: members that set_action_channel (and the other
// methods declared here) touch, each at its absolute offset from the object
// start. Pads stand in for the rest of the class (including its vtable) so the
// offsets match the original.

#ifndef WBRE_AGENT_H
#define WBRE_AGENT_H

#include <cmath>
#include <deque>
#include <vector>

#include "../src/game/my_agent_point_collector.h"
#include "../src/rgl/rgl_vec.h"
#include "item.h"
#include "rgl_math.h"
#include "rgl_quad.h"
#include "../src/rgl/rgl_entity.h"
#include "../src/rgl/rgl_particle_system.h"
#include "../src/rgl/rgl_fmod.h"
#include "../src/rgl/rgl_light.h"
#include "client_network.h"

// One entry of the shared `actions` table; 0x148 bytes. The fields the
// reconstructed code reads sit at 0xa5 (a behaviour flag) and 0x144 (the
// action id / priority word).
struct Action
{
    char data[0x148];
};

// Object an agent points at via its action-table field: the table base
// (0x00) and the number of valid entries (0x08).
struct Action_table
{
    Action *base; // 0x00
    int count;    // 0x08
};

// Per-hand action channel state; two of these (one per hand), 48 bytes each,
// at offset 0x7f8.
struct Agent_action_slot
{
    int state;                // 0x00
    int channel;              // 0x04
    int field_08;             // 0x08
    char pad_0c[0x14 - 0x0c]; // 0x0c
    int action_id;            // 0x14
    int action_id_b;          // 0x18
    float progress;           // 0x1c
    char pad_20[0x24 - 0x20]; // 0x20
    float speed;              // 0x24
    float progress_28;        // 0x28 set by agent_set_animation_progress
    char pad_2c[0x30 - 0x2c]; // 0x2c
};

// Two levels of pointers under the agent's input pointer (0xa38): the inner
// object exposes the base of a 0xe0-stride array at 0x70.
struct Agent_input_inner
{
    char pad_0[0x70];
    void *elems; // 0x70
};
// One entry of the agent's control-stream history deque: a control record
// plus its flags and rgl_cur_msec[2] expiry timestamp (0x30 bytes; a deque
// node buffer holds 10 of them, 480 B).
struct Control_stream_element
{
    char data[0x30];
};

// The bone part of an animation record block (an Anim_rec's +0x18): the record
// array itself plus the frame range it covers.
struct Anim_rec_bone
{
    char pad_0[0x8];
    void *records; // 0x08 one record per skeleton bone
    int start;     // 0x10 first frame
    int end;       // 0x14 one past the last frame
};

// One animation record of an action: the rglAnim_spec it is sampled through
// sits at 0x18, followed by the bone block it was built for.
struct Anim_rec
{
    char data[0x18];
    Anim_rec_bone bone; // 0x18
};

// Skeleton bone (0x248 bytes): its frame relative to its parent bone at
// 0x48 and relative to the skeleton at 0x88.
class rglMeta_mesh;
class rglMesh;
class rglLight;
class Missile;

// The part of a skeleton's animation state read by the game.
struct rglSkeleton_pose
{
    char pad_0[0xe0];
    float blend; // 0xe0 weight of the current animation, ramps up from 0
};
struct rglBone
{
    virtual void add_particle_system(rglParticle_system *ps)
    {
        if (meshes_1f0.size() != 0)
            meshes_1f0[0]->v_238.push_back(ps);
        else if (meta_meshes.size() != 0 && meta_meshes[0]->lods[0].meshes.size() != 0)
            meta_meshes[0]->lods[0].meshes[0]->v_238.push_back(ps);
    }

    virtual void add_light(rglLight *light)
    {
        rglMesh *mesh;
        if (meshes_1f0.size() != 0)
            mesh = meshes_1f0[0];
        else if (meta_meshes.size() != 0)
        {
            std::vector<rglMesh *> &meshes = meta_meshes[0]->lods[0].meshes;
            if (meshes.size() != 0)
                mesh = meshes[0];
            else
            {
                delete light;
                return;
            }
        }
        else
        {
            delete light;
            return;
        }
        rglLight *old = mesh->f_250;
        if (old)
            delete old;
        mesh->f_250 = light;
    }
    // WBRE_EQUIV _ZN7rglBone26get_particle_system_by_tagEPiPbi: loop-initialisation scheduling only; the target hoists the second loop's i=0 above its size computation, ours computes the count first (same result)
    virtual void get_particle_system_by_tag(int *result, bool *flag, int tag)
    {
        int index = -1;
        *flag = false;
        if (meshes_1f0.size() != 0)
        {
            std::vector<rglParticle_system *> &v = meshes_1f0[0]->v_238;
            for (size_t i = 0; i != v.size(); i++)
                if (v[i]->m_tag == tag)
                    index = (int)i;
        }
        if (meta_meshes.size() != 0)
        {
            std::vector<rglMesh *> &meshes = meta_meshes[0]->lods[0].meshes;
            if (meshes.size() != 0)
            {
                std::vector<rglParticle_system *> &v = meshes[0]->v_238;
                size_t i = 0;
                while (i != v.size())
                {
                    if (v[i]->m_tag == tag)
                    {
                        index = (int)i;
                        *flag = true;
                    }
                    i++;
                }
            }
        }
        *result = index;
    }

    rglBone();

    char pad_0[0x40];
    rglMatrix_frame local; // 0x48
    rglMatrix_frame frame; // 0x88
    char pad_c8[0xf8 - 0xc8];
    rglVec3 f_f8;                            // 0xf8 (1, 0, 0, 0)
    rglVec3 f_108;                           // 0x108 (0, 0, 0, untouched w)
    rglMat3 f_118;                           // 0x118 identity rotation
    int f_148;                               // 0x148
    int joint_limits[4];                     // 0x14c (-1000 sentinels)
    void *f_160[2];                          // 0x160 (null)
    rglVec3 f_170[2][2];                     // 0x170 (1, 0, 0, 0) axes
    rglVec3 f_1b0[2][2];                     // 0x1b0 (1, 0, 0, 0) axes
    std::vector<rglMesh *> meshes_1f0;       // 0x1f0 meshes attached to the bone
    std::vector<rglMeta_mesh *> meta_meshes; // 0x208 meshes attached to the bone
    int parent;                              // 0x220 parent bone index, -1 for the root
    int num_children;                        // 0x224 number of child bones
    int *children;                           // 0x228 child bone indices
    void *f_230;                             // 0x230
    float f_238;                             // 0x238 (1.0)
    float f_23c;                             // 0x23c (1.0)
    hkpEntity *entity;                       // 0x240 physics body of the bone
};

// Collision capsule of a skeleton bone, in the bone's frame (0x28 bytes).
struct rglBone_capsule
{
    char pad_0[0x4];
    rglVec3 a;    // 0x04
    rglVec3 b;    // 0x14
    float radius; // 0x24
};

// Bone of a skeleton model (0x1c0 bytes): its name and collision capsules.
struct rglSkeleton_model_bone
{
    char pad_0[0x90];
    rglString m_name; // 0x90 bone name
    float field_128;  // 0x128 ragdoll force scale (half the bone radius)
    char pad_12c[0x178 - 0x12c];
    std::vector<rglBone_capsule *> v_178;    // 0x178
    std::vector<rglBone_capsule *> v_190;    // 0x190
    std::vector<rglBone_capsule *> capsules; // 0x1a8 collision capsules
};

// The parts of a skeleton's model (rglSkeleton_model) used by the game.
struct rglSkeleton_model_data
{
    char pad_0[0xac];
    int num_bones; // 0xac
    char pad_b0[0xb8 - 0xb0];
    rglSkeleton_model_bone *bones; // 0xb8
};

// Minimal rglSkeleton: the bone array and the frames-valid flag.
class rglMesh;
// The animation spec an Anim_rec samples through; the game code only ever
// passes its address to rglSkeleton::get_object_bone_frame_in_anim, so its
// layout is not needed here.
struct rglAnim_spec;

struct rglSkeleton_anim_channel;
struct rglSkeleton
{
    int num_bones; // 0x00
    char pad_4[0x8 - 0x4];
    rglBone *bones;                // 0x08
    rglSkeleton_model_data *model; // 0x10
    char pad_18[0x40 - 0x18];
    std::vector<rglMesh *> meshes;           // 0x40 meshes attached to the whole skeleton
    std::vector<rglMeta_mesh *> meta_meshes; // 0x58 meshes attached to the whole skeleton
    union
    {
        rglSkeleton_pose *pose;                  // 0x70
        rglSkeleton_anim_channel *anim_channels; // 0x70
    };
    int num_anim_channels; // 0x78
    char pad_7c[0x80 - 0x7c];
    int *anim_channel_indices; // 0x80
    char pad_88[0x8c - 0x88];
    bool frames_valid; // 0x8c setup_frames() has run
    char pad_8d[0x90 - 0x8d];
    int field_90; // 0x90 cleared by setup_frames
    char pad_94[0x98 - 0x94];
    unsigned char field_98; // 0x98 set by end_rag_doll once the meshes have been deformed
    char pad_99[0xa4 - 0x99];
    int field_a4; // 0xa4 zero: frames come from setup_frames_dynamic

    rglQuat get_global_quat(int const &anim_channel, int const &bone);
    // Bone frame of an animation record's spec at a point in time; the body
    // lives in another TU (rgl skeleton code).
    rglMatrix_frame get_object_bone_frame_in_anim(rglAnim_spec const *spec, int const &bone, float const &dt);
    void setup_frames();
    void setup_frames_dynamic();
    void reloc_meta_mesh_to_bone(int const &bone, rglMeta_mesh *mesh, rglMatrix_frame const &frame);
    void remove_meta_mesh_without_delete(rglMeta_mesh *mesh);
    void remove_meta_mesh(rglMeta_mesh *mesh);
    rglParticle_system *get_particle_system_by_tag(int const &bone, int const &tag);
    void attach_anim_channels(int const &channels);
    void tick(rglEntity *entity, float dt, rglMatrix_frame const &frame);
    static void deform_mesh_Imp(rglSkeleton *skel, rglMesh *mesh);
    void deform_mesh(rglMesh *mesh, bool flag);
};

struct Agent_input_subobj
{
    char pad_0[0x10];
    int field_10; // 0x10 index of the agent's scene entity
    char pad_14[0x68 - 0x14];
    rglMatrix_frame frame; // 0x68 world frame
    char pad_a8[0x170 - 0xa8];
    bool field_170; // 0x170 script-set flag (opcode 2096)
    char pad_171[0x338 - 0x171];
    union
    {
        Agent_input_inner *inner; // 0x338
        rglSkeleton *skeleton;    // 0x338
    };
};

// A blow (hit) recorded on an agent; 0x88 bytes.
struct Blow
{
    char pad_0[0x4];          // 0x00
    int attacker_agent_no;    // 0x04
    rglVec3 burst_pos;        // 0x08 origin create_blood_burst sprays from
    rglVec3 burst_dir;        // 0x18 direction create_blood_burst orients by
    rglVec3 dir;              // 0x28 blow direction (16 bytes)
    int bone;                 // 0x38 0 abdomen, 7 spine, 9 head
    char pad_3c[0x40 - 0x3c]; // 0x3c
    float damage;             // 0x40 clamped to 1000
    float severity;           // 0x44 damage after armour
    int absorbed;             // 0x48 damage absorbed by armour
    int damage_type;          // 0x4c 0 cut, 1 pierce, 2 blunt
    int item_kind;            // 0x50 weapon item kind (-1: none)
    char pad_54[0x60 - 0x54]; // 0x54
    bool valid;               // 0x60
    char pad_61[0x64 - 0x61]; // 0x61
    rglTrueVec3 missile_dir;  // 0x64
    char pad_70[0x74 - 0x70]; // 0x70
    rglTrueVec3 missile_pos;  // 0x74
    char pad_80[0x84 - 0x80]; // 0x80
    int kill_info;            // 0x84 how the kill is shown in the kill messages (weapon icon)
};

// A melee attack being traced against defenders (partial).
struct Attack_rec
{
    int dir;                  // 0x00 attack direction: 0 thrust, 1 right, 2 left, 3 overhead
    char pad_4[0x10 - 0x4];   // 0x04
    float speed;              // 0x10 swing speed factor
    float hit_pos;            // 0x14 where along the swing it connected (0.5..1.1 sweet spot)
    char pad_18[0x1c - 0x18]; // 0x18
    int can_crush;            // 0x1c nonzero: a strong enough blow breaks through the parry
};

class hkpEntity;
class rglBody_part;
class rglCapsule;
class rglAI_mesh_face;

// One point of an agent's AI path; 0x18 bytes.
struct Agent_path_point
{
    char pad_0[0x8]; // 0x00
    rglVec3 pos;     // 0x08
};

// One entry of an agent's nearby-agent cache, kept sorted by distance; 0x38 bytes.
struct Agent_cache_record
{
    char pad_0[0x10];       // 0x00
    unsigned char field_10; // 0x10
    int agent_no;           // 0x14
    float dist2;            // 0x18 squared distance to the cached agent
    rglVec3 delta;          // 0x1c cached agent position minus own position
    rglBody_part *blocker;  // 0x30 what blocked the last line-of-sight check
};

// The agent's floating entities: the name label and the team banner, held
// side by side (Agent+0x940 -> +0x48).
struct Agent_label_entity
{
    char pad_0[0x164];  // 0x00
    unsigned int color; // 0x164 packed ARGB tint
    char pad_168[0x2b8 - 0x168];
    int visible; // 0x2b8
};

// The agent's label holder (entity_ptrs[26], Agent+0x940): the entity pair
// plus the scale the label entities are drawn at.
struct Agent_label_root
{
    char pad_0[0x48];            // 0x00
    Agent_label_entity **entity; // 0x48 [0] name label, [1] team banner
    char pad_50[0xc0 - 0x50];    // 0x50
    int enabled;                 // 0xc0 shows the labels at all
    char pad_c4[0x100 - 0xc4];   // 0xc4
    float scale;                 // 0x100
};

class Agent;
struct Agent_grid_node;
class hkpCapsuleShape;
// Inserts agent into the distance-sorted cache of count entries (at most 16) around pos.
void put_into_cache(const rglVec3 &pos, Agent_cache_record *cache, int &count, const Agent &agent);

class Agent
{
  public:
    // Destroys, in order: the control-stream deque (0x8c08), the two embedded
    // contact-point collectors (0x5c0, 0x390), the offer/relation vectors and
    // field_108. All of that comes from the member destructors above.
    virtual ~Agent() {}
    void _rgl_construct_obj() {}

    int get_currently_being_used_item_id() const;
    const Item *get_weapon_item_ref(int hand) const;
    const Item *get_weapon_item_ref(int hand);
    Item get_weapon_item(int hand) const;
    float get_shoot_speed() const;
    void get_ai_eye(rglVec3 &pos, rglVec3 &dir) const;
    rglVec3 get_agent_targeting_origin() const;
    rglVec3 get_dir_with_aim_error(rglVec3 dir, float aim_error);
    bool agent_is_visible(int agent_no, rglBody_part *obstacle);
    void do_ai_movement();
    bool compute_path();
    int ai_target_clear(int agent_no, int &blocker);
    int select_ranged_target();
    void fill_agent_cache();
    int select_nearest_cached_enemy();
    bool test_agent(int agent_no, unsigned int flags, float max_dist, float &dist);
    bool enemies_sighted();
    int select_agent(unsigned int flags, float max_dist);
    void get_formation_pos(rglVec3 &pos) const;
    void select_destination(rglVec3 &dest, rglQuad *&quad, const rglVec3 &center, const float &radius);
    void get_straight_velocity(rglVec2 &v) const;
    rglVec2 get_ideal_speed_human() const;
    void compute_body_rotation(float dt);
    // Rotation that carries the animation's bone orientation onto the current
    // pose, as a scalar the anim-difference helpers combine (defined in
    // src/game/agent_anim.cpp).
    float get_bone_rotation_to_pose(int const &bone, Anim_rec const &anim, float const &dt);
    void handle_body_rotation_horseback(const float &dt);
    int get_hand_mode() const;
    void get_attack_action_melee(int hand, int dir, int &ready_action, int &release_action) const;
    bool check_attack_dir_validity(int hand, int dir) const;
    void check_attack_defense_direction();
    void set_stand_action();
    void fix_movement_flags_for_allies_nearby();
    void become_knocked_down(const int &killer_agent_no);
    void become_dead(int const &, unsigned int const &, int const &, int const &, int const &, int,
                     rglVec3 const &, int);
    void ragdoll_recursive_add_force(const rglVec3 &force, const int &bone, const int &prev);
    void handle_combat_actions_melee_client(const float &dt);
    void handle_combat_actions_melee(const float &dt);
    void handle_combat_actions_ranged(const float &dt);
    void handle_combat_actions_defend();
    void handle_combat_actions(const float &dt);
    void set_human_ride_animation();
    void get_attack_action(const int &hand, const int &dir, int &ready_action, int &release_action) const;
    void get_defend_action(const int &dir_flags, int &ready_action, int &release_action) const;
    int get_striked_action(int strength);
    void fill_blow_kill_info(Blow &blow) const;
    void clear_agent_special_classes_with_leader();
    int get_immediate_enemy() const;
    int get_attacker_agent() const;
    int get_defend_movement_flag(const int &block_mode) const;
    int player_attack_dir(int enemy) const;
    int get_attack_dir(int hand) const;
    int select_melee_target();
    void set_special_class(const int &cls);
    void set_wielded_item(const int &hand, const int &slot);
    void update_weapons();
    void sheath_weapons();
    bool has_shield() const;
    float get_weapon_speed(int hand, bool mounted) const;
    int set_action_channel(const int &hand, const int &channel);
    // Out of line in the original (0x1096a20); defined in src/game/agent.cpp.
    int select_action_alternative(int hand);
    void handle_couched_lance_readiness(const float &dt);
    void reduce_couched_lance_readiness(const float &max);
    int get_death_animation(const int &attacker_agent_no);
    void get_reload_action(const Item_kind &kind);
    bool is_attack_ready_action(const int &action) const;
    bool is_attack_ready_left_action(const int &action) const;
    bool is_attack_ready_right_action(const int &action) const;
    bool is_attack_ready_up_action(const int &action) const;
    int is_musket_ready_action(const int &action) const;
    void handle_pushes();
    // Physics capsule for the agent's current shape (defined in agent_physics.cpp).
    hkpCapsuleShape *get_agent_current_shape(bool on_horse);
    void set_hit_points_client(const int &hp);
    void check_musket_behaviour(int, Item &, float, float, float);
    bool is_neutral(const Agent &other) const;
    bool is_updated_by_server(const int &mode);
    void set_ai_move_mode_hold();
    void tick_ai(const float &dt);
    void integrate_velocity(const float &dt);
    int attack_control_to_attack_dir(unsigned int) const;
    int is_attack_parried_action(const int &action) const;
    void get_force_weapon_type(bool *melee, bool *ranged);
    float move_speed() const;
    bool do_predict_movement() const;
    bool camera_attachable();
    void check_for_sprinting();
    void throw_kick();
    void update_cur_weapon_offset_for_lancer();
    void clear_meshes();
    bool can_use_item(int instance_no);
    int get_horse_to_mount();
    void set_ammo(const int &item_id, const int &amount);
    void add_blood_to_body_meshes(const rglVec3 &pos, float amount);
    void reset_sword_motion_blur();
    void check_update_weapons();
    void get_quick_body_obj_space(rglCapsule &cap);
    void get_body_capsule(rglCapsule &cap) const;
    // Classify an attack action id: which is 0 or 1 within its action pair (-1
    // for a non-attack action), type is the attack class 1..3 (0 if none).
    static void get_attack_action_info(const int &action, int &which, int &type)
    {
        which = -1;
        type = 0;
        switch (action)
        {
        case 200:
        case 220:
        case 255:
        case 270:
        case 280:
        case 305:
            type = 1;
            which = 0;
            return;
        case 201:
        case 221:
        case 256:
        case 271:
        case 281:
        case 306:
            type = 1;
            which = 1;
            return;
        case 205:
        case 225:
        case 260:
        case 275:
        case 285:
        case 300:
            type = 2;
            which = 0;
            return;
        case 206:
        case 226:
        case 261:
        case 276:
        case 286:
        case 301:
            type = 2;
            which = 1;
            return;
        case 210:
        case 235:
        case 265:
        case 290:
        case 478:
        case 484:
            type = 3;
            which = 0;
            return;
        case 211:
        case 236:
        case 266:
        case 291:
        case 479:
        case 485:
            type = 3;
            which = 1;
            return;
        case 215:
        case 230:
        case 240:
        case 245:
        case 250:
        case 295:
        case 489:
            which = 0;
            return;
        case 216:
        case 231:
        case 241:
        case 246:
        case 251:
        case 296:
        case 490:
            which = 1;
            return;
        }
    }
    // Map an attack action (which == 1 in get_attack_action_info) to the
    // corresponding blocked reaction action.
    static int get_attack_blocked_action(int action)
    {
        switch (action)
        {
        case 201:
            return 203;
        case 206:
            return 208;
        case 211:
            return 213;
        case 216:
            return 218;
        case 221:
            return 223;
        case 226:
            return 228;
        case 231:
            return 233;
        case 236:
            return 238;
        case 241:
            return 243;
        case 246:
            return 248;
        case 251:
            return 253;
        case 256:
            return 258;
        case 261:
            return 263;
        case 266:
            return 268;
        case 271:
            return 273;
        case 276:
            return 278;
        case 281:
            return 283;
        case 286:
            return 288;
        case 291:
            return 293;
        case 296:
            return 298;
        case 301:
            return 303;
        case 306:
            return 308;
        case 479:
            return 482;
        case 485:
            return 488;
        case 490:
            return 493;
        default:
            return -1;
        }
    }
    // Classify a defend action id: stage is 0..2 within the block (-1 for a
    // non-defend action), dir the defended direction (5 for a shield block).
    static void get_defend_action_info(const int &action, int &stage, int &dir)
    {
        stage = -1;
        dir = -1;
        switch (action)
        {
        case 310:
        case 319:
            dir = 5;
            stage = 0;
            return;
        case 311:
        case 320:
            dir = 5;
            stage = 1;
            return;
        case 324:
        case 344:
        case 364:
            dir = 0;
            stage = 0;
            return;
        case 325:
        case 345:
        case 365:
            dir = 0;
            stage = 1;
            return;
        case 326:
        case 346:
        case 366:
            dir = 0;
            stage = 2;
            return;
        case 329:
        case 349:
        case 369:
            dir = 3;
            stage = 0;
            return;
        case 330:
        case 350:
        case 370:
            dir = 3;
            stage = 1;
            return;
        case 331:
        case 351:
        case 371:
            dir = 3;
            stage = 2;
            return;
        case 334:
        case 354:
        case 374:
            dir = 1;
            stage = 0;
            return;
        case 335:
        case 355:
        case 375:
            dir = 1;
            stage = 1;
            return;
        case 336:
        case 356:
        case 376:
            dir = 1;
            stage = 2;
            return;
        case 339:
        case 359:
        case 379:
            dir = 2;
            stage = 0;
            return;
        case 340:
        case 360:
        case 380:
            dir = 2;
            stage = 1;
            return;
        case 341:
        case 361:
        case 381:
            dir = 2;
            stage = 2;
            return;
        case 312:
        case 321:
            dir = 5;
            stage = 2;
            break;
        }
    }
    void add_agent_offer(const int &agent_no, const float &duration);
    void check_cheer();
    float calculate_encumberance() const;
    int get_number_of_enemies_following();
    void make_voice_sound(const bool &flag, const int &sound, bool alt_channel);
    rglVec3 get_current_velocity_vec() const;
    bool check_collision_agent_limbs(const rglCapsule &cap, rglVec3 &hit_pos, rglVec3 &hit_normal,
                                     int &hit_bone) const;
    int check_ray_intersection(rglCapsule &cap, rglVec3 &hit_pos, int mask) const;
    void setup_sound_sample(const int &kind, const bool &flag);
    void make_splash_sound(float depth);
    void make_sound(const bool &flag, const int &sound, const int &priority, const float &pitch_variation);
    void play_sound(const bool &flag, int channel, const bool &positional, const int &sound,
                    const int &priority, const rglVec3 &pos, const float &pitch);
    void make_voice(const bool &flag, const int &voice);
    void add_stun(float);
    void register_parry(const Blow &blow, const Attack_rec &attack, const int &defend_kind, const float &dt);
    int is_attack_blocked_action(const int &action) const;
    int get_default_class() const;
    void clear_special_class();
    Item get_shield_on_back() const;
    bool is_charging() const;
    void refill_ammo(int);
    int get_total_ammo();
    void readjust_position_delta(const float &dt);
    bool is_enemy(const Agent &other) const;
    bool is_friend(const Agent &other) const;
    void change_attack_dir_on_chamber_block();
    void setup_action_channels();
    void refresh_label();
    void refresh_label_banner();
    // Per-frame updates; out of line in the original (defined in other TUs).
    void tick2();
    void tick_action_channels(float dt);
    void update_visibility();
    void update_entity_parameters();
    void set_group_no_client(const int &group_no);
    void set_horse_agent_id_client(const int &, const int &, const int &, const int &);
    int get_wielded_item(const int &hand) const;
    void drop_item(const int &slot, const int &count);
    // Puts the item in `slot` into the world as a scene prop at the agent's feet
    // (jittered by `force`), fires the -54 trigger and empties the slot.
    void drop_item_aux(const int &slot, const float &force);
    void get_shield_info(int slot, int &hp, int &max_hp) const;
    bool can_equip(const Item &item) const;
    void compute_slope(float dt);
    void set_look_dir_z_server(const float &z);
    void set_look_dir_z_client(const float &z);
    void set_movement_dirf_client(const float &angle);
    void set_look_dirf_server(const float &angle);
    void get_ai_input(float, Control_rec &control);
    void set_look_dirf_client(const float &angle);
    void start_parry_action(int current);
    void match_move_dir_with_look_dir(float dt);
    void set_movement_dirf_restricted(const float &dir, const float &dt);
    float handle_turning(const float &dt);
    int get_weapon_wield_index(const int &slot, const bool &off_hand) const;
    void get_ground_height_at(const rglVec3 &pos, float &height, rglQuad *&quad);
    void stop_running_away();
    void start_running_away(const rglVec3 &pos);
    void check_alarm();
    void decide_ai_simple_behavior();
    void set_next_action_0_client(const int &action);
    void set_next_action_1_client(const int &action);
    void set_item_0_id_client(const int &item_id);
    void set_item_1_id_client(const int &item_id);
    void set_item_2_id_client(const int &item_id);
    void set_item_3_id_client(const int &item_id);
    void set_item_alternative_usage_0_client(const int &usage);
    void set_item_alternative_usage_1_client(const int &usage);
    void set_item_alternative_usage_2_client(const int &usage);
    void set_item_alternative_usage_3_client(const int &usage);
    void set_item_0_item_flags_client(const int &flags);
    void set_item_1_item_flags_client(const int &flags);
    void set_item_2_item_flags_client(const int &flags);
    void set_item_3_item_flags_client(const int &flags);
    void clear_entity_and_meta_mesh_refs_after_removal();
    void do_single_step_move(const float &dt, const bool &flag);
    void try_equip_weapon(const int &slot);
    void set_currently_being_used_item_id(const int &id);
    void set_aisb(int state);
    rglAI_mesh_face *get_ai_face();
    void set_ai_move_target_agent(int agent_no);
    void set_ai_move_target_point(const rglVec3 &target, rglAI_mesh_face *face);
    void select_and_set_formation_pos(const rglVec3 &pos, const float &radius);
    void select_and_set_destination(const rglVec3 &pos, const float &radius);
    void select_and_set_destination_with_limit(const rglVec3 &pos, const float &radius, rglAI_mesh_face *face,
                                               const int &limit);
    void set_foot_action_for_client();
    void set_human_walk_animation(const rglVec2 &vel, const float &speed);
    void auto_select_weapon_mode();
    void set_position_client(const rglVec3 &pos);
    void copy_params_from_horse();
    Item get_ammo_info(int slot, int &ammo, int &max_ammo, int &ammo_slot) const;
    void create_blood_burst(float const &damage);
    bool weapon_mode_available(int mode) const;
    float get_weapon_quality(const Item &item, float dist, bool a, bool b) const;
    float get_weapon_mode_rating(int mode, float dist, bool a, bool b, bool &keep) const;
    void set_weapon_mode(int mode, float dist, bool a, bool b);
    void update_weapons_if_necessary(const int *wielded);
    void equip_next_weapon(int hand);
    void do_dynamics_havok(const float &dt, const bool &flag);
    void end_rag_doll(bool flag);
    void make_hands_parallel_to_ground();
    void leave_items_to_ground();
    void show_head();
    void hide_head();
    // Adds a missile that stuck into this agent's shield to its shield meshes
    // (defined out of line in the agent TU).
    void add_missile_to_shield(Missile *missile, rglMatrix_frame const &frame);
    void update_weapon_meshes();
    void refresh_meshes_and_encumbrance();
    void issue_order(int order);
    void update_haptic_mode();
    void update_quiver_meshes();
    void register_blow(Blow &blow, const bool &flag);
    static FMOD_RESULT voice_callback(FMOD_CHANNEL *channel, FMOD_CHANNEL_CALLBACKTYPE type, void *ud1,
                                      void *ud2);

    bool is_alive() const
    {
        return status == 1;
    }

    // Hit reaction: the lower-body action (if it is flagged 0x400 in the
    // action table) or else the upper-body one has animation id above 79.
    bool received_hit()
    {
        if (__builtin_expect((action_slot[0].action_id & 0xfff) > 79 && action_slot[0].state >= 0 &&
                                 (actions_table->base[action_slot[0].state].data[0xa5] & 4),
                             1))
            return true;
        return (action_slot[1].action_id & 0xfff) > 79;
    }

    int get_class() const;
    int attack_dir_to_movement_flag(int const &) const;
    int defend_dir_to_movement_flag(int const &) const;
    void update_position_grid_index();
    void sample_simulation_params(float const &);
    void process_ai_path(bool const &);
    float get_eye_height() const;
    void set_hit_points(float const &);
    bool is_defend_action(int const &) const;
    int get_weapon_item_props(int) const;

  private:
    friend class Agent_group_class;
    friend class rglAI_mesh;
    friend class Mission;
    friend class Missile;
    friend class Tactical_window;
    friend class Client_network;
    friend class Operation;
    friend class Network_player;
    friend void put_into_cache(const rglVec3 &pos, Agent_cache_record *cache, int &count, const Agent &agent);
    void set_next_action_client(const int &slot, const int &action);
    void set_item_id_aux(const int &slot, const int &item_id);
    void set_item_alternative_usage_client(const int &slot, const int &usage);
    void set_item_flags_aux(const int &slot, const int &flags);
    void compute_blow_damage(Blow &blow) const;
    // Out-of-line bodies of check_alarm / sample_simulation_params (file-local
    // in the original: the member itself only guards and tail-jumps to them).
    static void check_alarm_impl(Agent *self);
    static void sample_simulation_params_impl(Agent *self, float const &dt);

  public:
    int valid; // 0x0008 slot in use (rglStable_vector)

  private:
    int no;                   // 0x000c id in cur_mission->agents
    char pad_10[0x14 - 0x10]; // 0x0010
    rglVec3 facing;           // 0x0014
    float face_angle;         // 0x0024
    int used_item_id;         // 0x0028
    int type;                 // 0x002c agent_type_human / agent_type_horse
    unsigned int skin_no;     // 0x0030 index into face_gen's skins
    int status;               // 0x0034 1 while alive
    char pad_38[0x3c - 0x38]; // 0x0038
    int player_no;            // 0x003c multiplayer player controlling the agent (-1: none)
    char pad_40[0x44 - 0x40]; // 0x0040

  public:
    rglVec3 position; // 0x0044 (read by the script interpreter's try_for_agents)

  private:
    rglVec3 position_correction; // 0x0054 accumulated client-side position corrections
    float field_64;              // 0x0064
    int position_offset[3];      // 0x0068 position offset in 20-unit steps
    float face_heading;          // 0x0074
    float look_yaw;              // 0x0078 added to the body heading for the look direction
    float look_pitch;            // 0x007c
    char pad_80[0x88 - 0x80];    // 0x0080
    rglVec3 body_dir;            // 0x0088 body frame side axis
    rglVec3 body_fwd;            // 0x0098 body frame forward axis
    rglVec3 body_up;             // 0x00a8 body frame up axis
    char pad_b8[0xc8 - 0xb8];    // 0x00b8
    rglMatrix_frame frame;       // 0x00c8 render frame
    std::vector<int> field_108;  // 0x0108 buffer freed by ~Agent
  public:
    int horse_agent_no; // 0x0120 mount (riders)
    int rider_agent_no; // 0x0124 (horses)
  private:
    int field_128;                    // 0x0128
    int stand_action;                 // 0x012c idle action when nothing is wielded
    char pad_130[0x134 - 0x130];      // 0x0130
    unsigned char integrate_flag;     // 0x0134 bit 0: integrate on next tick
    char pad_135[0x138 - 0x135];      // 0x0135
    bool alt_crossbow_stance;         // 0x0138 crossbow attacks use the alternate ready/release actions
    char pad_139[0x140 - 0x139];      // 0x0139
    int integrate_timer_type;         // 0x0140 rgl_cur_msec index
    char pad_144[0x148 - 0x144];      // 0x0144
    long long integrate_msec;         // 0x0148 rgl_cur_msec value at last update
    int field_150;                    // 0x0150 reset to -1 when knocked down
    char pad_154[0x158 - 0x154];      // 0x0154
    std::vector<int> offer_agents;    // 0x0158 agents this agent has made an offer to
    std::vector<float> offer_expiry;  // 0x0170 when each offer lapses (rgl_cur_msec[2] seconds)
    bool has_relation_overrides;      // 0x0188
    std::vector<int> relation_agents; // 0x0190 agents with an overridden relation
    std::vector<int> relations;       // 0x01a8 their relation (-1 enemy, 0 neutral, 1 friend)
    int item_use_timer_type;          // 0x01c0 rgl_cur_msec index for the scene-prop use
    char pad_1c4[0x1c8 - 0x1c4];      // 0x01c4
    unsigned long item_use_msec;      // 0x01c8 when the current scene-prop use ends
    int attack_dir;                   // 0x01d0 direction of the attack being started
    char pad_1d4[0x1dc - 0x1d4];      // 0x01d4
    int field_1dc;                    // 0x01dc nonzero: an attack release can't be cancelled into a parry
    char pad_1e0[0x220 - 0x1e0];      // 0x01e0
    float field_220;                  // 0x0220 reset to -2e7 when the weapons change
    char pad_224[0x230 - 0x224];      // 0x0224
    union
    {
        rglMatrix_frame weapon_bone_frame; // 0x0230 world frame of bone 19 (the hand)
        struct
        {
            char pad_230[0x260 - 0x230];
            float field_260; // 0x0260 reset to -2e7 when the weapons change
            char pad_264[0x270 - 0x264];
        };
    };
    int defend_timer_type;       // 0x0270 rgl_cur_msec index
    unsigned long defend_msec;   // 0x0278 when the current defend direction was chosen
    int attack_timer_type;       // 0x0280 rgl_cur_msec index
    unsigned long attack_msec;   // 0x0288 when the current attack direction was chosen
    char pad_290[0x2a0 - 0x290]; // 0x0290
    float field_2a0;             // 0x02a0 copied from the mount
    float field_2a4;             // 0x02a4
    int controller;              // 0x02a8 1: AI
    char pad_2ac[0x2c0 - 0x2ac]; // 0x02ac
  public:
    float height_scale; // 0x02c0
  private:
    float lance_offset;          // 0x02c4 couched lance pushed forward in the hand
    char pad_2c8[0x2cc - 0x2c8]; // 0x02c8
    float turn_blend;            // 0x02cc 0..0.5: how much of the turn step tracks the timestep

  public:
    int troop_no; // 0x02d0 (read by the file-static class helpers)

  private:
    Item item;                       // 0x02d4 own item (horses); item_id -1 none
    float rider_yaw_offset;          // 0x02dc (horses) centre of the rider's allowed body turn
    int field_2e0;                   // 0x02e0
    rglVec3 position_delta;          // 0x02e4 eased back towards 0 by readjust_position_delta
    float kick_vel_x;                // 0x02f4 horizontal velocity x for throw/kick speed
    float kick_vel_y;                // 0x02f8 horizontal velocity y for throw/kick speed
    char pad_2fc[0x308 - 0x2fc];     // 0x02fc
    unsigned int gait_flags;         // 0x0308 low 3 bits: horse gait
    bool sprinting;                  // 0x030c
    bool sprint_requested;           // 0x030d set by check_for_sprinting
    char pad_30e[0x320 - 0x30e];     // 0x030e
    int sprint_timer_type;           // 0x0320 rgl_cur_msec index
    unsigned long sprint_start_msec; // 0x0328 when sprinting may start
    int stun_timer_type;             // 0x0330 rgl_cur_msec index
    char pad_334[0x338 - 0x334];     // 0x0334
    long long stun_msec;             // 0x0338 stun end time in rgl_cur_msec units
    char pad_340[0x364 - 0x340];     // 0x0340
    float couched_lance_readiness;   // 0x0364 0..1
    int couched_lance_ready;         // 0x0368 set above 0.9 readiness, cleared below 0.01
    char pad_36c[0x370 - 0x36c];     // 0x036c

  public:
    rglQuad *ground_quad; // 0x0370 quad the agent stands on

  private:
    char pad_378[0x37c - 0x378];                // 0x0378
    float turn_rate_limit;                      // 0x037c smoothed maximum turning speed (rad/s)
    rglVec3 ai_face_pos;                        // 0x0380 position ai_face was last looked up for
    hkpAllCdPointCollector contact_collector_1; // 0x0390 embedded contact-point collector
    char pad_3b0[0x5c0 - 0x3b0];                // 0x03b0
    hkpAllCdPointCollector contact_collector_2; // 0x05c0 embedded contact-point collector
    char pad_5e0[0x7f0 - 0x5e0];                // 0x05e0

  public:
    void *physics_entity; // 0x07f0

  private:
    Agent_action_slot action_slot[2]; // 0x07f8 (48 bytes each)
    Action_table *actions_table;      // 0x0858
    int field_860;                    // 0x0860
    unsigned int action_flags;        // 0x0864 bit 2: weapon-specific alternatives, bit 3: mounted ones
    char pad_868[0x870 - 0x868];      // 0x0868
    void *entity_ptrs[28];            // 0x0870 (entity pointer table)
    char pad_950[0x958 - 0x950];      // 0x0950
    rglParticle_system *particle_system_958; // 0x0958 hoof-dust system (Mission::add_particle_systems)
    rglParticle_system *particle_system_960; // 0x0960 first water-splash system
    rglParticle_system *particle_system_968; // 0x0968 second water-splash system
    rglParticle_system *particle_system_970; // 0x0970 third water-splash system
    int field_978;                           // 0x0978 seeds the voice pitch
    char pad_97c[0x980 - 0x97c];             // 0x097c
    int team;                                // 0x0980
    int group_no_client;                     // 0x0984 group index for client-side orders
    int special_class;                       // 0x0988 group override, -1 none
    char pad_98c[0x990 - 0x98c];             // 0x098c
    int timer_type;                          // 0x0990 rgl_cur_msec index
    unsigned long class_change_msec;         // 0x0998 set_special_class time + 1500 s
    char pad_9a0[0x9a4 - 0x9a0];             // 0x09a0
    Item item_slot[10]; // 0x09a4 4 weapon slots (cur_ammo bits 8..11: reload progress), then armour
    unsigned char item_slot_flag[10];   // 0x09f4 per-slot picked-up marker
    char pad_9fe[0xa00 - 0x9fe];        // 0x09fe
    int wielded[2];                     // 0x0a00 item slot held in each hand (-1 none)
    int wielded_mesh_slot[2];           // 0x0a08 slot whose weapon mesh is shown in each hand (-1 none)
    int field_a10;                      // 0x0a10 nonzero: the off hand holds nothing usable
    int alternate_mode[4];              // 0x0a14 per slot: use the item's alternative (next) kind
    int armor[3];                       // 0x0a24 head, body, leg armour
    float equipment_weight;             // 0x0a30 total weight carried
    float field_a34;                    // 0x0a34
    Agent_input_subobj *input;          // 0x0a38
    char pad_a40[0xa44 - 0xa40];        // 0x0a40
    rglVec3 move_target;                // 0x0a44 point the AI is moving to
    rglVec3 formation_target;           // 0x0a54 group formation position (zeroed for a plain move target)
    char pad_a64[0xa68 - 0xa64];        // 0x0a64
    rglAI_mesh_face *move_target_face;  // 0x0a68 AI mesh face of move_target
    rglAI_mesh_face *field_a70;         // 0x0a70 another AI mesh face (cleared with move_target_face)
    int field_a78;                      // 0x0a78
    float field_a7c;                    // 0x0a7c arrive radius at move_target
    char pad_a80[0xa84 - 0xa80];        // 0x0a80
    rglVec3 aim_dir;                    // 0x0a84 unit vector the AI aims along
    char pad_a94[0xac0 - 0xa94];        // 0x0a94
    float ai_state_timer;               // 0x0ac0 time left in the AI state (cleared when the alarm is raised)
    bool field_ac4;                     // 0x0ac4 set when a ranged attack is dropped for a closing target
    char pad_ac5[0xac8 - 0xac5];        // 0x0ac5
    unsigned int alarm_flags;           // 0x0ac8 bit 0: alarm active
    int ai_state;                       // 0x0acc AI behavior state
    int field_ad0;                      // 0x0ad0 script-readable (opcode 2082)
    char pad_ad4[0xae4 - 0xad4];        // 0x0ad4
    int field_ae4;                      // 0x0ae4 set to 2 when the ranged target is blocked
    char pad_ae8[0xb20 - 0xae8];        // 0x0ae8
    int field_b20;                      // 0x0b20 rgl_cur_msec index for field_b28
    char pad_b24[0xb28 - 0xb24];        // 0x0b24
    unsigned long field_b28;            // 0x0b28 when a friend last blocked the way
    int field_b30;                      // 0x0b30 rgl_cur_msec index for field_b38
    char pad_b34[0xb38 - 0xb34];        // 0x0b34
    unsigned long field_b38;            // 0x0b38 next formation-hold check time
    bool field_b40;                     // 0x0b40 formation-hold checks enabled
    char pad_b41[0xb48 - 0xb41];        // 0x0b41
    int follow_agent_no;                // 0x0b48 agent this one is going after
    int field_b4c;                      // 0x0b4c script-readable (opcode 2080)
    char pad_b50[0xb58 - 0xb50];        // 0x0b50
    rglAI_mesh_face *path_faces[1023];  // 0x0b58 AI faces parallel to the path points
    Agent_path_point path_points[1024]; // 0x2b50 AI path, last point = destination
    char pad_8b50[0x8b58 - 0x8b50];     // 0x8b50
    int field_8b58;                     // 0x8b58
    int path_index;                     // 0x8b5c path point being walked to
    int num_path_points;                // 0x8b60
    unsigned char field_8b64;           // 0x8b64
    char pad_8b65[0x8b6c - 0x8b65];     // 0x8b65
    int field_8b6c;                     // 0x8b6c
    int ai_substate;                    // 0x8b70 cleared on entering a new ai_state
    float formation_file;               // 0x8b74 sideways offset in the formation
    float formation_rank;               // 0x8b78 forward offset in the formation
    float formation_jitter_x;           // 0x8b7c
    float formation_jitter_y;           // 0x8b80
    rglVec3 flee_target;                // 0x8b84 point start_running_away sent the agent to
    float field_8b94;                   // 0x8b94 mounted AI speed
    float field_8b98;                   // 0x8b98 AI steering angle (radians)
    rglVec2 field_8b9c;                 // 0x8b9c x/y offset to the movement target
    char pad_8ba4[0x8ba8 - 0x8ba4];     // 0x8ba4
    int field_8ba8;                     // 0x8ba8 rgl_cur_msec index for field_8bb0
    char pad_8bac[0x8bb0 - 0x8bac];     // 0x8bac
    unsigned long field_8bb0;           // 0x8bb0 random AI recheck time
    int field_8bb8;                     // 0x8bb8 rgl_cur_msec index for field_8bc0
    char pad_8bbc[0x8bc0 - 0x8bbc];     // 0x8bbc
    unsigned long field_8bc0;           // 0x8bc0 melee AI decision time
    int field_8bc8;                     // 0x8bc8 AI movement state bits
    int field_8bcc;                     // 0x8bcc mounted slope hysteresis
  public:
    int field_8bd0; // 0x8bd0
  private:
    char pad_8bd4[0x8bd8 - 0x8bd4]; // 0x8bd4
    int field_8bd8;                 // 0x8bd8 last ai_target_clear result
    float field_8bdc;               // 0x8bdc AI heading (atan2 of the move direction)
    union
    {
        struct
        {
            float field_8be0; // 0x8be0 atan2 pair (y source, negated)
            float field_8be4; // 0x8be4 atan2 pair (x source)
            float field_8be8; // 0x8be8 look pitch input, clamped to +-0.999 into look_dir.z
            float field_8bec; // 0x8bec
        };
        rglVec3 ai_move_dir; // 0x8be0 AI movement direction written by do_ai_movement
    };
    float field_8bf0; // 0x8bf0 AI turn rate (0..1)
    float field_8bf4; // 0x8bf4 time of the last turn-rate update (s)
    int field_8bf8;   // 0x8bf8 copied to control.agent_flags_lo
    int field_8bfc;   // 0x8bfc copied to control.agent_flags_hi
    char pad_8c00[0x8c04 - 0x8c00];
    int field_8c04;                                    // 0x8c04 bit 17 set by set_weapon_mode
    std::deque<Control_stream_element> control_stream; // 0x8c08 input-history records (ends 0x8c58)
    char input_control[0x25];                          // 0x8c58 copy of the latest Control_rec
    char pad_8c7d[0x8c80 - 0x8c7d];
    Agent_cache_record ai_cache[16]; // 0x8c80 nearby agents, nearest first
    int num_ai_cache;                // 0x9000
    char pad_9004[0x9008 - 0x9004];  // 0x9004
    float field_9008;                // 0x9008 stuck metric (-1..1)
    rglMatrix_frame frame_900c;      // 0x900c script-readable frame (agent_get_... position)
    int field_904c;                  // 0x904c
    int preferred_weapon_slot;       // 0x9050 weapon slot kept when the rating ties to it (-1 none)
    char pad_9054[0x905c - 0x9054];  // 0x9054
    int field_905c;                  // 0x905c bit 0: crouching (lowers the aim point)
    float field_9060;                // 0x9060 script-set (value / 3.6)
    float field_9064;                // 0x9064 seconds (set from ms by script)
    bool weapon_mode_dirty;          // 0x9068 re-run auto_select_weapon_mode on the next AI state change
    char pad_9069[0x9070 - 0x9069];
    int field_9070;   // 0x9070 attack/defend input state (-2: held, <0: none, 0..3: index)
    int field_9074;   // 0x9074 checked for agent_class 1 before re-applying field_9070
    int field_9078;   // 0x9078 input timer state (-2: clears a flag bit, <0: skip)
    float field_907c; // 0x907c seconds threshold vs the field_9080 timer
    int field_9080;   // 0x9080 rgl_cur_msec index of the input timer
    char pad_9084[0x9088 - 0x9084];
    unsigned long field_9088; // 0x9088 rgl_cur_msec value the input timer was set to
    int num_attackers;        // 0x9090
    int attack_action;        // 0x9094 attack ready action being played
    int attack_release;       // 0x9098 its release action
  public:
    int agent_class;                    // 0x909c
    int field_90a0;                     // 0x90a0
    int field_90a4;                     // 0x90a4
    char pad_90a8[0x90bc - 0x90a8];     // 0x90a8
    int parry_action;                   // 0x90bc defend ready action being played
    int parry_release;                  // 0x90c0 its release action
    int next_parry_action;              // 0x90c4 defend action requested by the network
    int next_parry_release;             // 0x90c8
    int next_attack_action;             // 0x90cc attack action requested by the network
    int next_attack_release;            // 0x90d0
    int next_attack_dir;                // 0x90d4
    float field_90d8;                   // 0x90d8 compared against 0.2 by the kick-clear check
    char pad_90dc[0x90e4 - 0x90dc];     // 0x90dc
    int reload_action;                  // 0x90e4
    char pad_90e8[0x9100 - 0x90e8];     // 0x90e8
    rglVec3 client_position;            // 0x9100 last position received from the server
    int client_timer_type;              // 0x9110 rgl_cur_msec index
    unsigned long client_position_msec; // 0x9118 time client_position was received
    rglVec3 client_sim_position;        // 0x9120 position the client smoothing last ran against
    rglVec3 client_velocity;            // 0x9130 velocity reported for a client-side agent
    int last_blow_valid;                // 0x9140 nonzero: a blow has been stored
    char pad_9144[4];                   // 0x9144
    Blow last_blow;                     // 0x9148
    unsigned char field_91d0;           // 0x91d0
    char pad_91d1[0x91e8 - 0x91d1];     // 0x91d1
    float field_91e8;                   // 0x91e8
    float field_91ec;                   // 0x91ec
    float field_91f0;                   // 0x91f0
    float speed_multiplier;             // 0x91f4
    float field_91f8;                   // 0x91f8
    float field_91fc;                   // 0x91fc movement modifier sent to clients
    rglVec3 vel;                        // 0x9200
    rglVec3 pos_vel;                    // 0x9210
    rglVec3 field_9220;                 // 0x9220 copied to formation_target of agents following this one
    float turn_accum;                   // 0x9230 recent turning, decaying
    int ride_rotation_kind;             // 0x9234 bits 12-15 of the riding action id
    float body_rotation;                // 0x9238 upper body yaw relative to the movement direction
    bool body_rotation_active;          // 0x923c still turning towards the target
    char pad_923d[0x9244 - 0x923d];     // 0x923d
    float slope;                        // 0x9244 smoothed ground pitch along the facing (radians)
    char pad_9248[0x924c - 0x9248];     // 0x9248
    int weapon_mode;                    // 0x924c current weapon mode chosen by set_weapon_mode
    char pad_9250[0x9258 - 0x9250];     // 0x9250
    float field_9258;                   // 0x9258
    char pad_925c[0x9260 - 0x925c];     // 0x925c
    int sprint_energy;                  // 0x9260 forward movement input; sprinting needs > 0
    int move_side;                      // 0x9264 sideways movement input
    char pad_9268[0x9298 - 0x9268];     // 0x9268
    int mission_entry_no;               // 0x9298 mission entry that spawned this agent
    char pad_929c[0x92a4 - 0x929c];     // 0x929c
    float hit_points_base;              // 0x92a4 hit points restored on knock-down
    float hit_points_f;                 // 0x92a8
    int hit_points_i;                   // 0x92ac
    char pad_92b0[0x92b4 - 0x92b0];     // 0x92b0
    int field_92b4;                     // 0x92b4 read by opcode 1723 (vals[2] == 0)
    int field_92b8;                     // 0x92b8 read by opcode 1723 (vals[2] != 0)
    char pad_92bc[0x92d4 - 0x92bc];     // 0x92bc
    unsigned char field_92d4;           // 0x92d4 set by tick2 when a riderless corpse nears the map edge
    char pad_92d5[0x92e8 - 0x92d5];     // 0x92d5
    bool field_92e8;                    // 0x92e8 nonzero: thinner quick body capsule
    char pad_92ea[0x92f0 - 0x92ea];     // 0x92ea
    int field_92f0;                     // 0x92f0 rgl_cur_msec index for the corpse fade timer
    unsigned long field_92f8;           // 0x92f8 when the corpse state was last set
    char pad_9300[0x9310 - 0x9300];     // 0x9300
    int field_9310;                     // 0x9310 rgl_cur_msec index read by the kick-clear check
    char pad_9314[0x9318 - 0x9314];     // 0x9314
    unsigned long field_9318;           // 0x9318 rgl_cur_msec value the kick-clear check ages out
    char pad_9320[0x9330 - 0x9320];     // 0x9320
    int field_9330;                     // 0x9330 rgl_cur_msec index for field_9338
    unsigned long field_9338;           // 0x9338 next stuck re-path time
    int death_timer_type;               // 0x9340 rgl_cur_msec index
    unsigned long death_msec;           // 0x9348 time of death
    char pad_9350[0x9384 - 0x9350];     // 0x9350
    int field_9384;                     // 0x9384 humans get a quick body capsule only when 2
    unsigned char field_9388;           // 0x9388 corpse fade state, raised by end_rag_doll
    char pad_9389[0x9390 - 0x9389];     // 0x9389
    long long field_9390;               // 0x9390 cleared by end_rag_doll
    char pad_9398[0x939c - 0x9398];     // 0x9398
    int field_939c;                     // 0x939c nonzero: tick2 checks the corpse-edge state
    int voice_channel_a;                // 0x93a0 FMOD channel index of voice sound A (-1 none)
    int voice_channel_b;                // 0x93a4 FMOD channel index of voice sound B (-1 none)
    int loop_sound_channel;             // 0x93a8 FMOD channel of the looping weapon sound (-1 none)
    char pad_93ac[0x93b8 - 0x93ac];     // 0x93ac
    rglAI_mesh_face *ai_face;           // 0x93b8 AI-mesh face the agent stands on
    int field_93c0;                     // 0x93c0 cleared by end_rag_doll
    char pad_93c4[0x93f8 - 0x93c4];     // 0x93c4
    int field_93f8;                     // 0x93f8 physics world index handed back by end_rag_doll
    char pad_93fc[0x9434 - 0x93fc];     // 0x93fc
    float walk_anim_speed;              // 0x9434
    char pad_9438[0x9438 - 0x9438];     // 0x9438
    int attached_object;                // 0x9438 mission object whose frame follows the agent (-1 none)
    float attach_offset_x;              // 0x943c offset added to the attached object's frame (x column)
    float attach_offset_y;              // 0x9440 (y column)
    float attach_offset_z;              // 0x9444 (z column)
    float field_9448;                   // 0x9448
    char pad_944c[0x9450 - 0x944c];     // 0x944c
    float field_9450;                   // 0x9450
    float body_rotation_min;            // 0x9454
    float body_rotation_max;            // 0x9458
    char pad_945c[0x9460 - 0x945c];     // 0x945c
    int grid_x;                         // 0x9460 agent-grid cell x
    int grid_y;                         // 0x9464 agent-grid cell y
    Agent_grid_node *grid_node;         // 0x9468 entry in that cell's list
    unsigned int prev_flags_hi;         // 0x9470 high word of agent_flags at the last direction check
    float look_yaw_extra;               // 0x9474
    rglVec3 look_dir;                   // 0x9478 facing direction (z is the look pitch's sine)
    float look_turn_rate;               // 0x9488 recent look turning, 0..1
    float look_turn_time;               // 0x948c time of the last look update (seconds)
    union
    {
        unsigned long long agent_flags; // 0x9490 action flags (bit 40: no sprinting)
        struct
        {
            unsigned int agent_flags_lo; // 0x9490 low word of the action flags
            unsigned int agent_flags_hi; // 0x9494 high word of the action flags
        };
    };
    bool face_look_dir;             // 0x9498 snap the heading to look_yaw_extra when turning
    char pad_9499[0x94c0 - 0x9499]; // 0x9499 (sizeof(Agent): rglStable_vector stride)
};

extern int rgl_HLSL_mode;
extern unsigned long rgl_cur_msec[5]; // per timer type

// Clears the motion-blur state of the right-hand weapon's meshes (first mesh
// of each level of detail) so a fresh swing starts without a trail.
inline void Agent::reset_sword_motion_blur()
{
    int hand = 0;
    int idx0 = get_wielded_item(hand);
    if (rgl_HLSL_mode != 0)
    {
        int idx = idx0 + 9;
        hand = 0;
        if (get_wielded_item(hand) >= 0)
        {
            rglMeta_mesh *mm = (rglMeta_mesh *)entity_ptrs[idx];
            if (mm != 0)
            {
                int n = mm->num_lods;
                for (int i = 0; i < n; i++)
                {
                    rglMesh *mesh = mm->lods[i].meshes[0];
                    mesh->f_174 = 0;
                    mesh->color = 0xffffffff;
                    if ((mesh->material->flags & 0x700) == 0x700)
                        mesh->sorting_key_valid = false;
                }
            }
        }
    }
}

// WBRE_EQUIV _ZN5Agent10throw_kickEv: kick_vel_y stays in a register across the sqrtf fallback (the target reloads it) and the squares are summed in the other order
// Kicks: during an attack (the second channel's ready/release states) the
// kick is action 20; otherwise the run speed (plus a share of the forward
// speed) picks 21..23, or 24 when standing.
inline void Agent::throw_kick()
{
    float speed = sqrtf(kick_vel_x * kick_vel_x + kick_vel_y * kick_vel_y);
    if (kick_vel_y > 0.3f)
        speed += kick_vel_y * 0.5f;
    int action = 24;
    int which, type, stage, dir;
    if (action_slot[1].state >= 0)
    {
        get_attack_action_info(action_slot[1].state, which, type);
        if (which >= 0)
        {
            action = 20;
            goto done;
        }
        get_defend_action_info(action_slot[1].state, stage, dir);
        if (stage >= 0)
        {
            action = 20;
            goto done;
        }
    }
    if (speed > 3.5f)
        action = 21;
    else if (speed > 2.3f)
        action = 22;
    else if (speed > 1.1f)
        action = 23;
done:
    int hand = 0;
    set_action_channel(hand, action);
}

// WBRE_EQUIV _ZN5Agent15add_agent_offerERKiRKf: identical reads/writes, order, duration folding and push_back tail; the scan runs as the target's pointer-bounded do/while over the expiry vector (bound = expiry.begin() + the agents vector's byte distance, entered only when that distance holds >=1 int) instead of a counted for-loop, which is block placement/codegen only.
inline void Agent::add_agent_offer(const int &agent_no, const float &duration)
{
    float now = (float)(long long)rgl_cur_msec[2] / 100000.0f;
    int *a = &*offer_agents.begin();
    int *const a_end = &*offer_agents.end();
    // the target bounds the scan with expiry.begin() + the agents vector's byte
    // distance and walks the expiry pointer, entering only when that distance
    // holds at least one int
    std::ptrdiff_t dist = reinterpret_cast<const char *>(a_end) - reinterpret_cast<const char *>(a);
    float *e = offer_expiry.data();
    float *const e_end = reinterpret_cast<float *>(reinterpret_cast<char *>(e) + dist);
    bool found = false;
    if ((dist >> 2) != 0)
        do
        {
            if (e[0] < now)
            {
                if (a[0] != agent_no)
                {
                    a[0] = agent_no;
                    e[0] = (duration == 0.0f ? 100000.0f : duration) + now;
                    found = true;
                    ++a;
                    ++e;
                    continue;
                }
            }
            else if (a[0] != agent_no)
            {
                ++a;
                ++e;
                continue;
            }
            float t = (duration == 0.0f ? 100000.0f : duration) + now;
            found = true;
            e[0] = t > e[0] ? t : e[0];
            ++a;
            ++e;
        } while (e != e_end);
    if (found)
        return;
    offer_agents.push_back(agent_no);
    offer_expiry.push_back(now + (duration == 0.0f ? 100000.0f : duration));
}

// Entry of the mission's agent-grid cell lists.
struct Agent_grid_node
{
    Agent_grid_node *next; // 0x00
    Agent *agent;          // 0x08
};

#endif
