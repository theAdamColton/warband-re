// Agent physics: capsules, ground queries, pushes and ragdoll/horse physics.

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
#include <new>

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

static void update_position_grid_index_detail(Agent *agent);
struct hkVector4f
{
    float v[4];
    char extra;
};
hkVector4f get_hk_vec(const rglVec3 &v);

class hkpKeyframedRigidMotion
{
  public:
    void applyForce(float dt, const hkVector4f &force);
};

// WBRE_EQUIV _ZN5Agent18integrate_velocityERKf: load/store scheduling of the vector add differs
// Applies the velocity to the position unless a pending integrate is due.
void Agent::integrate_velocity(const float &dt)
{
    if ((integrate_flag & 1) &&
        (float)(long long)(rgl_cur_msec[integrate_timer_type] - integrate_msec) / 100000.0f >= 0.0f)
        return;
    pos_vel = pos_vel + vel;
}
void Agent::get_ground_height_at(const rglVec3 &pos, float &height, rglQuad *&quad)
{
    cur_mission->scene->get_ground_height_at(pos, height, quad);
}
void Agent::update_position_grid_index()
{
    if ((unsigned)(basic_game.mode - 2) <= 1)
        update_position_grid_index_detail(this);
}
void Agent::handle_pushes()
{
    if (!field_91d0)
        return;
    field_91d0 = 0;
    if (type == 0)
        handle_pushes_detail(this);
}
// WBRE_EQUIV _ZN5Agent27ragdoll_recursive_add_forceERK7rglVec3RKiS4_: identical force propagation, clamp and random recursion; GCC register allocation, temp stack slots, dt clamp (maxss vs select) and loop layout differ [demoted seed=0x83ed3dcdbae2ae12: run #13 (small): call #21 differs: target=_Z10get_hk_vecRK7rglVec3((('stack', b'\x00\x00\x00\x00\x00\x00\x00\x00'),)) vs]
void Agent::ragdoll_recursive_add_force(const rglVec3 &force, const int &bone, const int &prev)
{
    rglSkeleton *skeleton = input->skeleton;
    rglBone &b = skeleton->bones[bone];
    if (b.entity)
    {
        float scale = skeleton->model->bones[bone].field_128 * 0.5f;
        if (scale < 10.0f)
        {
            if (scale < 1.0f)
                scale = 1.0f;
        }
        else
            scale = 10.0f;
        rglVec3 f = force * scale;
        f.w = 0;
        hkVector4f hk = {};
        hk = get_hk_vec(f);
        float dt = 0.025f;
        if (!(dt > rgl_dt[2]))
            dt = rgl_dt[2];
        b.entity->activate();
        ((hkpKeyframedRigidMotion *)((char *)b.entity + 0x150))->applyForce(dt, hk);
    }
    for (int i = 0; i < b.num_children; i++)
    {
        int &child = b.children[i];
        float scale = (float)(vc_rand() % 15817) / 15817.0f * 0.3f + 0.4f;
        rglVec3 f = force * scale;
        f.w = 0;
        if (child != bone)
            ragdoll_recursive_add_force(f, child, bone);
    }
}
// WBRE_EQUIV _ZN5Agent22copy_params_from_horseEv: identical copies and physics update; GCC schedules the independent field_64/facing/face_angle copies in a different order
void Agent::copy_params_from_horse()
{
    Agent &horse = cur_mission->agents[horse_agent_no];
    position = horse.position;
    position_offset[0] = horse.position_offset[0];
    position_offset[1] = horse.position_offset[1];
    position_offset[2] = horse.position_offset[2];
    position_correction = horse.position_correction;
    facing = horse.facing;
    face_angle = horse.face_angle;
    field_64 = horse.field_64;
    face_heading = horse.face_heading;
    field_2a0 = horse.field_2a0;
    field_9220 = horse.field_9220;
    pos_vel = horse.pos_vel;
    ground_quad = horse.ground_quad;
    *(rglVec2 *)&kick_vel_x = *(const rglVec2 *)&horse.kick_vel_x;
    *(int *)&integrate_flag = *(const int *)&horse.integrate_flag;
    position_delta = horse.position_delta;
    if (physics_entity)
    {
        hkVector4f p = get_hk_vec(horse.position);
        p.v[2] += 2.6f;
        hkpShapePhantom *horse_phantom = ((hkpCharacterProxy *)horse.physics_entity)->getShapePhantom();
        hkpShapePhantom *phantom = ((hkpCharacterProxy *)physics_entity)->getShapePhantom();
        phantom->setTransform(*(hkTransformf *)((char *)horse_phantom + 0xf0));
        ((hkpCharacterProxy *)physics_entity)->setPosition(p);
    }
}
// WBRE_EQUIV _ZNK5Agent16get_body_capsuleER10rglCapsule: register allocation and block layout differ
// Fills the body capsule in world space: humans span from between the spine
// bones to the head bone of the posed skeleton (or a fixed upright capsule,
// with a warning, when there is no entity), horses lie along their back.
void Agent::get_body_capsule(rglCapsule &cap) const
{
    rglVec3 a, b;
    float r;
    if (type == 0)
    {
        if (input == 0)
        {
            rgl_window_manager.post_message_line(rglString("WARNING:CHECK INVALID ENTITY"), -1, false);
            rglVec3 up, half;
            up.x = 0.0f;
            up.y = 0.0f;
            up.z = horse_agent_no == -1 ? 0.8f : 1.5f;
            half.x = 0.0f;
            half.y = 0.0f;
            half.z = 0.5f;
            rglVec3 c = position + up;
            a = c - half;
            b = c + half;
            r = 0.4f;
        }
        else
        {
            rglBone *bones = input->skeleton->bones;
            a = (frame.transform_to_parent(bones[6].frame.o) + frame.transform_to_parent(bones[3].frame.o)) *
                0.5f;
            b = frame.transform_to_parent(bones[9].frame.o);
            r = height_scale * 0.38f;
        }
    }
    else
    {
        rglVec3 lo, hi;
        lo.x = 0.0f;
        lo.y = -0.3f;
        lo.z = 0.8f;
        hi.x = 0.0f;
        hi.y = 0.8f;
        hi.z = 0.85f;
        a = position + lo;
        b = position + hi;
        r = 0.6f;
    }
    cap.radius = r;
    cap.local_a = a;
    cap.local_b = b;
    cap.refresh_min_max();
}
// WBRE_EQUIV _ZN5Agent24get_quick_body_obj_spaceER10rglCapsule: register allocation and block layout differ
// Fills the quick collision capsule in the agent's object space: the torso for
// humans (between the spine and head bones when the skeleton is posed), the
// barrel for horses. A capsule that should not collide is parked far below.
void Agent::get_quick_body_obj_space(rglCapsule &cap)
{
    rglVec3 a, b;
    float r;
    float s = height_scale;
    if (type == 0)
    {
        rglVec3 base, delta, lo, hi;
        base.x = 0.0f;
        base.y = 0.0f;
        base.z = horse_agent_no == -1 ? 0.95f : 1.5f;
        delta.x = position_delta.x;
        delta.y = position_delta.y;
        delta.z = position_delta.z;
        rglVec3 p = base * s - delta;
        lo.x = 0.0f;
        lo.y = 0.0f;
        lo.z = -0.2f;
        hi.x = 0.0f;
        hi.y = 0.0f;
        hi.z = 0.5f;
        a = p + lo * s;
        b = p + hi * s;
        if (input != 0 && (action_slot[0].action_id & 0x800000))
        {
            rglBone *bones = input->skeleton->bones;
            a = (bones[2].frame.o + bones[5].frame.o) * 0.5f;
            b = bones[9].frame.o;
        }
        r = field_92e8 ? 0.25f : 0.37f;
        if (field_9384 != 2)
        {
            r = 0.0f;
            a.z = -1000.0f;
            b.z = -1000.1f;
        }
    }
    else
    {
        rglVec3 lo, hi;
        lo.x = 0.0f;
        lo.y = -0.3f;
        lo.z = 1.05f;
        hi.x = 0.0f;
        hi.y = 0.67f;
        hi.z = 1.15f;
        a = lo * s;
        b = hi * s;
        r = field_92e8 ? 0.25f : 0.4f;
        if (type == 1 && status != 1)
        {
            r = 0.0f;
            a.z = -1000.0f;
            b.z = -1000.1f;
        }
    }
    cap.radius = r;
    cap.world_a = a;
    cap.world_b = b;
    cap.refresh_min_max();
}

// One physics step: gravity (unless a pending integrate is due), velocity
// integration, Havok dynamics, then the velocity is cleared.
void Agent::do_single_step_move(const float &dt, const bool &flag)
{
    if (!(integrate_flag & 1) ||
        !((float)(long long)(rgl_cur_msec[integrate_timer_type] - integrate_msec) / 100000.0f >= 0.0f))
        vel.z -= 9.8f * dt;
    integrate_velocity(dt);
    do_dynamics_havok(dt, flag);
    vel.x = 0.0f;
    vel.y = 0.0f;
    vel.z = 0.0f;
    readjust_position_delta(dt);
}

// Per-thread Havok memory router; the allocator servicing shape allocations
// sits at 0x58 (mirrors the declaration in rgl_havok_stub.h; this TU keeps its
// own 17-byte hkVector4f so get_hk_vec returns through memory).
struct hkMemoryRouter
{
    char pad_00[0x58];
    void *allocator; // 0x58
    static __thread hkMemoryRouter *s_memoryRouter;
};

class hkpCapsuleShape
{
  public:
    hkpCapsuleShape(hkVector4f const &a, hkVector4f const &b, float radius);
    char pad_[0x40];
};

// Builds the agent's Havok collision capsule: a vertical segment scaled by the
// agent's height (widened when riding), allocated from the per-thread router
// and constructed in place; offset 0x10 of the shape points back at the agent.
// WBRE_WIP _ZN5Agent23get_agent_current_shapeEb: faithful reconstruction (same capsule geometry, TLS-router
// allocation, in-place capsule construction and owner back-pointer), but the target reaches its per-thread
// Havok router through a TLS pointer (fs: read via a GOT slot) and the gate's comparator rejects the
// TPOFF32 relocation (precedent: rglPhysicsManager::create_physics_world); no landing-pad cleanup for
// exceptions out of allocate()/the shape constructor.
hkpCapsuleShape *Agent::get_agent_current_shape(bool on_horse)
{
    rglCapsule cap;
    float s = height_scale;
    if (type == 0)
    {
        cap.world_a.x = 0.0f * s + 0.0f * s;
        cap.world_a.y = 0.0f * s;
        cap.world_a.z = s * -0.2f + s * 0.95f;
        cap.world_b.x = 0.0f;
        cap.world_b.y = 0.0f;
        cap.world_b.z = s * 0.5f + s * 0.95f;
        cap.world_a.w = 0.0f;
        cap.world_b.w = 0.0f;
        if (on_horse)
        {
            cap.world_a.z -= 0.25f;
            cap.world_b.z += 0.25f;
            cap.radius = 0.125f;
        }
        else
            cap.radius = 0.25f;
    }
    else if (on_horse)
    {
        cap.world_a.x = 0.0f * s + 0.0f * s;
        cap.world_a.y = -0.3f;
        cap.world_a.z = (s * -0.2f + s * 0.95f) - 0.4f;
        cap.world_b.x = -0.3f;
        cap.world_b.y = 0.0f;
        cap.world_b.z = (s * 0.5f + s * 0.95f) + 0.4f;
        cap.world_a.w = 0.0f;
        cap.world_b.w = 0.0f;
        cap.radius = 0.34f;
    }
    else
    {
        cap.world_a.x = 0.0f * s + 0.0f * s;
        cap.world_a.y = s * -0.3f;
        cap.world_a.z = s * 1.05f;
        cap.world_b.x = 0.0f;
        cap.world_b.y = s * 0.67f;
        cap.world_b.z = s * 1.15f;
        cap.world_a.w = 0.0f;
        cap.world_b.w = 0.0f;
        cap.radius = 0.4f;
    }
    hkVector4f va = get_hk_vec(cap.world_a);
    hkVector4f vb = get_hk_vec(cap.world_b);
    void *allocator = hkMemoryRouter::s_memoryRouter->allocator;
    void *(*allocate)(void *, size_t) = (void *(*)(void *, size_t))((*(void ***)allocator)[2]);
    float r = type == 0 ? cap.radius : cap.radius * 0.75f;
    hkpCapsuleShape *shape = new (allocate(allocator, 0x40)) hkpCapsuleShape(va, vb, r);
    *(void **)((char *)shape + 0x10) = this;
    return shape;
}
