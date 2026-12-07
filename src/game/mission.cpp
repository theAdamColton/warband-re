// Mission out-of-line (global) methods. See include/mission.h for the layout.

// Keep rglHash_vector::operator[] out of line here so callers emit the shared
// template instance instead of inlining the header definition.
#define WBRE_NO_HASH_VECTOR_OP_DEF
#define WBRE_NO_RGL_VEC2_NORMALIZE_DEF

#define WBRE_NO_MISSION_DELETE_OBJECT_DEF
#include "../../include/mission.h"
#include "../../include/game_keys.h"
#include "../../include/multiplayer_data.h"
#include "../rgl/rgl_entity.h"
#include "../rgl/rgl_strategic_entity.h"
#include "../rgl/rgl_particle_system_manager.h"
#include "../rgl/rgl_scene.h"
#include "../../include/rgl_quad.h"
#include "../../include/terrain_gen_window.h"

#include <cmath>

// Same bit-stream layout as include/network_buffer.h, declared with out-of-line
// append methods so the calls keep their original target.
class Network_buffer
{
  public:
    void append_vec3(rglVec3 const &v, int const &bits, float const &scale, float const &offset);
    void append_int(int const &value, int const &bits, int const &offset);
    rglVec3 read_vec3(int const &bits, float const &scale, float const &offset);
    int read_int(int const &bits, int const &offset);

    int f0_;
    int capacity_bits_;
    unsigned char inline_[0x5e0];
    unsigned char *heap_;
    unsigned char *ptr_;
    int num_bits_;
    int write_bit_;
    void *f6_;
};

extern void append_bits_from_uint32_to_buffer(unsigned int *buffer, int &pos, unsigned int const &value,
                                              unsigned int const &bits);
extern void read_bits_from_buffer_to_uint32(unsigned int const *buffer, int &pos, unsigned int &value,
                                            int const &bits, int const &sign_bits);

static inline void network_buffer_ensure_capacity(Network_buffer &buffer, int const &needed)
{
    if (needed > buffer.capacity_bits_)
    {
        while (needed > buffer.capacity_bits_)
            buffer.capacity_bits_ += buffer.capacity_bits_;
        unsigned char *p = new unsigned char[buffer.capacity_bits_ >> 3];
        int bytes = buffer.num_bits_ >> 3;
        if (buffer.num_bits_ & 7)
            bytes++;
        memcpy(p, buffer.ptr_, bytes);
        if (buffer.heap_)
            operator delete(buffer.heap_);
        buffer.heap_ = p;
        buffer.ptr_ = p;
    }
}

struct MPL_event;

struct Network_manager
{
    char pad_0[0x38];
    int field_38; // 0x38
    int field_3c; // 0x3c
    char pad_40[0x44 - 0x40];
    int field_44;       // 0x44
    int item_bits;      // 0x48
    int prop_kind_bits; // 0x4c bits of the scene-prop kind (sub_kind_no)

    void get_create_new_missile_event(MPL_event &event, int const &missile_no);
    void get_assign_player_to_agent_event(MPL_event &event, int const &a, int const &b);
    void get_create_blood_stains_and_particles_event(MPL_event &event, int const &a, int const &b,
                                                     rglVec3 const &v1, rglVec3 const &v2, rglVec3 const &v3,
                                                     float const &f, int const &c);
};
extern Network_manager network_manager;

// Server half of the network manager, embedded at +0xf0.
struct Server_network
{
    void broadcast_event_to_players_on_map(MPL_event const &event);
};

struct MPL_event
{
    MPL_event();
    char pad_0[0x228];
};

// Same layout as the copy in combat_message.cpp; the calls bind to its methods.
class Combat_message
{
  public:
    Combat_message() : x(-1), y(-1), z(2), count(0) {}

    void init_combat_message(const int &a, const int &b, const int &c);
    void add_message_value(const int &v);
    void display_message();

    int x;              // 0x0
    int y;              // 0x4
    int z;              // 0x8
    int values[32];     // 0xc
    unsigned int count; // 0x8c
};

static int const missile_position_bits = 17;
static float const missile_position_scale = -50.0f;
static float const missile_position_offset = 0.01f;
static int const missile_direction_bits = 9;
static float const missile_direction_scale = -1.01f;
static float const missile_direction_offset = 0.005f;
static int const missile_ten_bits = 10;
static int const missile_twelve_bits = 12;
static float const missile_speed_scale = 0.05f;
static int const missile_minus_one = -1;
static int const missile_thirty_two_bits = 32;
static int const missile_zero_offset = 0;
static int const agent_position_bits = 7;
static int const agent_position_offset = -3;
// Mission-object serialisation: the type/kind, the flag, the position (three
// 17-bit components) and the orientation (four 12-bit components).
static int const object_kind_bits = 4;
static int const object_frame_bits = 99; // 3 * 17 + 4 * 12
static float const object_position_offset = 50.0f;
static float const object_position_scale = 0.01f;
static float const object_orientation_offset = 1.01f;
static float const object_orientation_scale = 0.0005f;
static float const object_zero = 0.0f;
static float const object_half = 0.5f;
static float const object_one = 1.0f;

// Defined here, where the mission loops inline it; other files call the
// out-of-line copy.
template <class T> inline void rglStable_vector<T>::next(int &id)
{
    id++;
    while (id < num && !(*this)[id].valid)
        id++;
}

// WBRE_EQUIV _ZN7Mission44multiplayer_callback_write_missile_to_bufferEiR14Network_buffer: identical serialisation; GCC keeps the quantised value and the 12-bit count in swapped stack slots and turns the 0.5 rounding test into a cmov where the target branches
void Mission::multiplayer_callback_write_missile_to_buffer(int missile_no, Network_buffer &buffer)
{
    Missile &missile = missiles[(unsigned)missile_no];
    buffer.append_vec3(missile.f_80, missile_position_bits, missile_position_scale, missile_position_offset);
    buffer.append_vec3(missile.f_b0, missile_direction_bits, missile_direction_scale,
                       missile_direction_offset);
    unsigned int needed = buffer.num_bits_ + 12;
    if ((int)needed > buffer.capacity_bits_)
        network_buffer_ensure_capacity(buffer, needed);
    float scaled = missile.f_2030 / 0.05f;
    float whole = floorf(scaled);
    unsigned int value = (int)whole;
    // !(frac <= 0.5) keeps the target's unordered (NaN) increment: ucomiss sets
    // CF for NaN, so the cmov rounds up even when frac is NaN.
    if (!(scaled - whole <= 0.5f))
        value = (int)whole + 1;
    needed = 12;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.write_bit_, value, needed);
    buffer.num_bits_ += 12;
    buffer.append_int(missile.f_202c, missile_ten_bits, missile_minus_one);
    buffer.append_int(missile.f_2048, network_manager.item_bits, missile_minus_one);
    buffer.append_int(missile.f_204c, missile_thirty_two_bits, missile_zero_offset);
    buffer.append_int(missile.item_id, network_manager.item_bits, missile_minus_one);
    buffer.append_int(missile.f_2054, missile_thirty_two_bits, missile_zero_offset);
}

// WBRE_EQUIV _ZN7Mission42multiplayer_callback_write_agent_to_bufferEiR14Network_buffer: same six appends, ten item-slot iterations, quantised speed and status bit; the target leaves its capacity growth in two cold outlined blocks (0xfdd4e0) where GCC 5.4 inlines it and keeps the agent base in one register
int Mission::multiplayer_callback_write_agent_to_buffer(int agent_no, Network_buffer &buffer)
{
    Agent &agent = agents[(unsigned)agent_no];
    buffer.append_int(agent.player_no, network_manager.field_38, missile_minus_one);
    buffer.append_int(agent.troop_no, network_manager.field_44, missile_minus_one);
    buffer.append_int(agent.team, network_manager.field_3c, missile_minus_one);
    buffer.append_int(agent.group_no_client, network_manager.field_38, missile_minus_one);
    int field_bits = missile_thirty_two_bits;
    int field_offset = missile_zero_offset;
    buffer.append_int(agent.field_2e0, field_bits, field_offset);
    for (int i = 0; i < 10; i++)
    {
        int needed = buffer.num_bits_ + network_manager.item_bits;
        if (needed > buffer.capacity_bits_)
            network_buffer_ensure_capacity(buffer, needed);
        unsigned int value = agent.item_slot[i].item_id + 1;
        int bits = network_manager.item_bits;
        append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.write_bit_, value, bits);
        buffer.num_bits_ += bits;
    }
    buffer.append_int(agent.item.item_id, network_manager.item_bits, missile_minus_one);
    buffer.append_int(agent.horse_agent_no, missile_ten_bits, missile_minus_one);
    buffer.append_int(agent.rider_agent_no, missile_ten_bits, missile_minus_one);
    buffer.append_vec3(agent.position, missile_position_bits, missile_position_scale,
                       missile_position_offset);

    unsigned int needed = buffer.num_bits_ + 10;
    if ((int)needed > buffer.capacity_bits_)
        network_buffer_ensure_capacity(buffer, needed);

    float scaled = (agent.face_angle + 4.0f) / 0.01f;
    float whole = floorf(scaled);
    int speed = (int)whole;
    // !(frac <= 0.5) keeps the target's unordered (NaN) increment: ucomiss sets
    // CF for NaN, so the cmov rounds up even when frac is NaN.
    if (!(scaled - whole <= 0.5f))
        speed = (int)whole + 1;
    unsigned int speed_value = (unsigned int)speed;
    int speed_bits = 10;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.write_bit_, speed_value,
                                      speed_bits);
    buffer.num_bits_ += 10;

    buffer.append_int(agent.position_offset[0], agent_position_bits, agent_position_offset);
    buffer.append_int(agent.position_offset[1], agent_position_bits, agent_position_offset);
    buffer.append_int(agent.position_offset[2], agent_position_bits, agent_position_offset);

    unsigned int status_value = agent.status != 1;
    needed = buffer.num_bits_ + 1;
    if ((int)needed > buffer.capacity_bits_)
        network_buffer_ensure_capacity(buffer, needed);
    unsigned int status_bits = 1;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.write_bit_, status_value,
                                      status_bits);
    buffer.num_bits_ += 1;
    return 0;
}

// Writes one mission object to the network buffer: its type, scene-prop kind
// and m_258, the caller's flag as 32 bits, then the object frame as three
// 17-bit position components and its rotation as four 12-bit components
// quantised from a quaternion-like encoding of the 3x3 rotation (when the
// trace is positive the four components come straight off the matrix, else the
// largest diagonal element selects which component is which).
// WBRE_EQUIV _ZN7Mission51multiplayer_callback_write_mission_object_to_bufferEiR14Network_bufferRKb: same appends (type/kind/m_258 through Network_buffer::append_int, the flag as 32 bits, one capacity check for the 3x17 + 4x12 block, num_bits_ += 99) and the same quaternion-style encoding of the frame rotation, but GCC 5.4 keeps the matrix indices in more registers, spills the four components to its own frame slots, lays out a bigger frame (1663 vs 1446 bytes) and keeps its own copy of the capacity-growth block instead of the target's shared .part clone (frame layout, scheduling and cold-block sharing only)
void Mission::multiplayer_callback_write_mission_object_to_buffer(int object, Network_buffer &buffer,
                                                                  bool const &flag)
{
    Mission_object &obj = mission_objects[(unsigned int)object];
    int bits = missile_thirty_two_bits;
    int offset = missile_zero_offset;
    buffer.append_int(obj.meta_type, object_kind_bits, missile_minus_one);
    buffer.append_int(obj.sub_kind_no, network_manager.prop_kind_bits, missile_zero_offset);
    buffer.append_int(obj.m_258, bits, offset);

    unsigned int value = flag;
    int needed = buffer.num_bits_ + bits;
    if ((int)needed > buffer.capacity_bits_)
        network_buffer_ensure_capacity(buffer, needed);
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.write_bit_, value, bits);
    buffer.num_bits_ += bits;

    needed = buffer.num_bits_ + object_frame_bits;
    if ((int)needed > buffer.capacity_bits_)
        network_buffer_ensure_capacity(buffer, needed);

    // The frame rotation as a flat row-major matrix; element (i, j) is m[4*i+j].
    float const *m = (float const *)&obj.m_1c.rot_s.x;
    float components[4];
    float trace = m[0] + m[5] + m[10];
    if (trace > object_zero)
    {
        float length = sqrtf(trace + object_one);
        float inv = object_half / length;
        components[3] = object_half * length;
        components[0] = (m[6] - m[9]) * inv;
        components[1] = (m[8] - m[2]) * inv;
        components[2] = (m[1] - m[4]) * inv;
    }
    else
    {
        int next_index[3] = {1, 2, 0};
        int k = m[5] > m[0];
        if (m[10] > m[5 * k])
            k = 2;
        int p = next_index[k];
        int q = next_index[p];
        float length = sqrtf(m[5 * k] - (m[5 * p] + m[5 * q]) + object_one);
        float inv = (length == object_zero) ? length : object_half / length;
        components[k] = object_half * length;
        components[3] = (m[4 * p + q] - m[4 * q + p]) * inv;
        components[p] = (m[4 * k + p] + m[4 * p + k]) * inv;
        components[q] = (m[4 * k + q] + m[4 * q + k]) * inv;
    }

    // The target quantises through a 64-bit cvttss2si, so an out-of-range or
    // NaN component keeps the low half of the 64-bit indefinite value (0).
    int position_bits = missile_position_bits;
    int x = (int)(long)((obj.m_1c.o.x + object_position_offset) / object_position_scale);
    int y = (int)(long)((obj.m_1c.o.y + object_position_offset) / object_position_scale);
    int z = (int)(long)((obj.m_1c.o.z + object_position_offset) / object_position_scale);
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.write_bit_, x, position_bits);
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.write_bit_, y, position_bits);
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.write_bit_, z, position_bits);

    int orientation_bits = missile_twelve_bits;
    int c3 = (int)(long)((components[3] + object_orientation_offset) / object_orientation_scale);
    int c0 = (int)(long)((components[0] + object_orientation_offset) / object_orientation_scale);
    int c1 = (int)(long)((components[1] + object_orientation_offset) / object_orientation_scale);
    int c2 = (int)(long)((components[2] + object_orientation_offset) / object_orientation_scale);
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.write_bit_, c3, orientation_bits);
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.write_bit_, c0, orientation_bits);
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.write_bit_, c1, orientation_bits);
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.write_bit_, c2, orientation_bits);
    buffer.num_bits_ += object_frame_bits;
}

// WBRE_EQUIV _ZN7Mission47multiplayer_callback_create_missile_from_bufferEiR14Network_bufferRKbS3_: the bound check folds write_bit + 12 <= num_bits into write_bit + 11 < num_bits (constant and branch polarity) and GCC lays the speed block out cold; identical logic
void Mission::multiplayer_callback_create_missile_from_buffer(int param_1, Network_buffer &buffer,
                                                              bool const &param_3, bool const &param_4)
{
    rglVec3 position =
        buffer.read_vec3(missile_position_bits, missile_position_scale, missile_position_offset);
    rglVec3 direction =
        buffer.read_vec3(missile_direction_bits, missile_direction_scale, missile_direction_offset);
    unsigned int value = 0;
    float speed = 0.0f;
    int next_bit = buffer.write_bit_ + 12;
    if (next_bit <= buffer.num_bits_)
    {
        int sign_bits = 0;
        read_bits_from_buffer_to_uint32((unsigned int const *)buffer.ptr_, buffer.write_bit_, value,
                                        missile_twelve_bits, sign_bits);
        speed += (float)value * missile_speed_scale;
    }
    rglVec3 scaled = direction * speed;
    float length = scaled.normalize();
    int field = buffer.read_int(missile_ten_bits, missile_minus_one);
    Item item1;
    item1.item_id = buffer.read_int(network_manager.item_bits, missile_minus_one);
    item1.cur_ammo = buffer.read_int(missile_thirty_two_bits, missile_zero_offset);
    Item item2;
    item2.item_id = buffer.read_int(network_manager.item_bits, missile_minus_one);
    item2.cur_ammo = buffer.read_int(missile_thirty_two_bits, missile_zero_offset);
    if (param_3)
    {
        bool flag = false;
        add_missile_aux(flag, position, scaled, direction, item1, item2, field, length, param_1);
    }
}

// WBRE_EQUIV _ZN7Mission45multiplayer_callback_create_agent_from_bufferEiR14Network_bufferRKbS3_: identical reads, spawn and cleanup; GCC 5.4 lays the locals out at different frame offsets, rotates the item-loop latch and shares the -1/10/7 rodata constants where the target keeps one copy per site (frame layout, scheduling and rodata mapping only)
// Creates the agent a server told this client to spawn: reads the same
// serialisation as multiplayer_callback_write_agent_to_buffer, then (when the
// first flag is set) spawns it at an identity frame rotated by the received
// facing, copies the position offsets and horse id, and for a non-alive
// status removes the freshly created entity.
void Mission::multiplayer_callback_create_agent_from_buffer(int agent_no, Network_buffer &buffer,
                                                            bool const &create, bool const &param_4)
{
    rglMatrix_frame frame;
    frame.rot_s.x = 1.0f;
    frame.rot_s.y = 0.0f;
    frame.rot_s.z = 0.0f;
    frame.rot_f.x = 0.0f;
    frame.rot_f.y = 1.0f;
    frame.rot_f.z = 0.0f;
    frame.rot_u.x = 0.0f;
    frame.rot_u.y = 0.0f;
    frame.rot_u.z = 1.0f;
    frame.o.x = 0.0f;
    frame.o.y = 0.0f;
    frame.o.z = 100000.0f;
    int player_no = buffer.read_int(network_manager.field_38, missile_minus_one);
    int troop_no = buffer.read_int(network_manager.field_44, missile_minus_one);
    int team_no = buffer.read_int(network_manager.field_3c, missile_minus_one);
    int group_no = buffer.read_int(network_manager.field_38, missile_minus_one);
    int thirty_two = 32;
    int seed_offset = (int)0x80000000;
    int seed = buffer.read_int(thirty_two, seed_offset);
    int item_ids[10];
    for (int i = 0; i < 10; i++)
    {
        int value = 0;
        if (buffer.write_bit_ + network_manager.item_bits <= buffer.num_bits_)
        {
            int sign_bits = 0;
            unsigned int v = 0;
            read_bits_from_buffer_to_uint32((unsigned int const *)buffer.ptr_, buffer.write_bit_, v,
                                            network_manager.item_bits, sign_bits);
            value = (int)v - 1;
        }
        item_ids[i] = value;
    }
    Item item;
    item.assign_item_kind(buffer.read_int(network_manager.item_bits, missile_minus_one));
    int horse_agent_no = buffer.read_int(missile_ten_bits, missile_minus_one);
    int rider_agent_no = buffer.read_int(missile_ten_bits, missile_minus_one);
    rglVec3 position =
        buffer.read_vec3(missile_position_bits, missile_position_scale, missile_position_offset);
    float angle = 0.0f;
    if (buffer.write_bit_ + missile_ten_bits <= buffer.num_bits_)
    {
        int sign_bits = 0;
        unsigned int v = 0;
        read_bits_from_buffer_to_uint32((unsigned int const *)buffer.ptr_, buffer.write_bit_, v,
                                        missile_ten_bits, sign_bits);
        angle = (float)v * 0.01f - 4.0f;
    }
    int pos_offset_0 = buffer.read_int(agent_position_bits, agent_position_offset);
    int pos_offset_1 = buffer.read_int(agent_position_bits, agent_position_offset);
    int pos_offset_2 = buffer.read_int(agent_position_bits, agent_position_offset);
    int status_value = 0;
    if (buffer.write_bit_ < buffer.num_bits_)
    {
        int one = 1;
        int sign_bits = 0;
        read_bits_from_buffer_to_uint32((unsigned int const *)buffer.ptr_, buffer.write_bit_,
                                        *(unsigned int *)&status_value, one, sign_bits);
    }
    frame.o = position;
    if (create)
    {
        frame.rotate_about_up(angle);
        // The player's slot is computed in 32 bits and used zero-extended, the
        // troop number sign-extended (as in the target).
        long troop_slot = troop_no;
        if (player_no >= 0)
            troop_slot = (unsigned int)(multiplayer_data.players[player_no].field_f2e8 + 1);
        int face = (unsigned int)cur_game->troop_kinds[troop_slot].flags & 0xf;
        Item horse_item; // out: add_agent_aux writes it before any read
        int id =
            add_agent_aux(frame, -1, troop_no, -1, -1, team_no, group_no, seed, face, 0x1ff, 0,
                          missile_ten_bits, item_ids, player_no, agent_no, horse_item, item, rider_agent_no);
        Agent &agent = agents[(unsigned)id];
        agent.position_offset[0] = pos_offset_0;
        agent.position_offset[1] = pos_offset_1;
        agent.position_offset[2] = pos_offset_2;
        if (status_value != 0)
        {
            agent.status = 5;
            agent.field_9384 = 4;
            agent.field_92f8 = rgl_cur_msec[agent.field_92f0];
            scene->do_remove(agent.input->field_10);
            agent.clear_entity_and_meta_mesh_refs_after_removal();
        }
        agent.horse_agent_no = horse_agent_no;
    }
}

// An agent counts as an enemy of a missing one.
bool Mission::is_enemy(const int &a, const int &b) const
{
    if (a < 0 || b < 0)
        return true;
    return agents.chunks[(unsigned)a >> 4][a & 15].is_enemy(agents.chunks[(unsigned)b >> 4][b & 15]);
}

bool Mission::is_friend(const int &a, const int &b) const
{
    if (a < 0 || b < 0)
        return false;
    return agents.chunks[(unsigned)a >> 4][a & 15].is_friend(agents.chunks[(unsigned)b >> 4][b & 15]);
}

// WBRE_EQUIV _ZN7Mission21display_order_messageERKiS1_S1_S1_: local layout and register allocation differ (standalone header TUs keep the message at a different stack base); identical calls, group scans and order clamping
// Builds and shows the combat line for an order given to a group.
void Mission::display_order_message(int const &team_no, int const &order, int const &agent_no,
                                    int const &value)
{
    Combat_message message;
    Agent &agent = agents[(unsigned)agent_no];
    int player_no = agent.player_no;
    int none;
    const int *from = &agent.player_no;
    if (player_no < 0 || multiplayer_data.players[player_no].status != 2)
    {
        none = -1;
        from = &none;
    }
    int one = 1;
    message.init_combat_message(*from, agent_no, one);
    message.add_message_value(value);
    if (order < 0)
    {
        Group_orders *groups = teams[team_no].groups;
        Group_orders *groups_end = teams[team_no].groups_end;
        int group = 0;
        if (basic_game.mode == 0)
        {
            Group_orders *p = groups;
            while (p != groups + 9 && p->field_0 == agent_no)
                p++;
            if (p == groups + 9)
            {
                group = -1;
                message.add_message_value(group);
            }
            else
            {
                long num_groups = groups_end - groups;
                for (int i = 0; (unsigned long)i < (unsigned long)num_groups; i++)
                    if (groups[i].field_0 == agent_no)
                        message.add_message_value(i);
            }
        }
        else if (groups[0].field_0 == agent_no && groups[1].field_0 == agent_no &&
                 groups[2].field_0 == agent_no)
        {
            group = -1;
            message.add_message_value(group);
        }
        else
        {
            for (int i = 0; i < 3; i++)
                if (groups[i].field_0 == agent_no)
                    message.add_message_value(i);
        }
    }
    else if (order < 9)
    {
        message.add_message_value(order);
    }
    else
    {
        int none = -1;
        message.add_message_value(none);
    }
    message.display_message();
}

// WBRE_EQUIV _ZN7Mission11add_missileERKbRK7rglVec3S4_RK4ItemS7_i: register allocation and stack-slot reuse differ (the horse kick velocity and the network event share target slots); identical velocity formula, calls and broadcast guard
// Spawns a missile shot from the given agent (or with a plain direction when
// there is no agent) and tells the clients when hosting.
unsigned int Mission::add_missile(bool const &flag, rglVec3 const &position, rglVec3 const &direction,
                                  Item const &item1, Item const &item2, int agent_no)
{
    rglVec3 local;
    float speed;
    if (agent_no < 0)
    {
        local.x = 0.0f;
        local.y = 0.0f;
        local.z = 0.0f;
        if (item1.item_id < 0)
            speed = 0.0f;
        else
            speed = (float)item_kinds[item1.item_id].horse_speed;
    }
    else
    {
        Agent &agent = agents[(unsigned)agent_no];
        int horse_no = agent.horse_agent_no;
        rglVec3 velocity;
        if (horse_no < 0)
        {
            velocity.x = agent.kick_vel_x;
            velocity.y = agent.kick_vel_y;
        }
        else
        {
            velocity.x = agents[(unsigned)horse_no].kick_vel_x;
            velocity.y = agents[(unsigned)horse_no].kick_vel_y;
        }
        velocity.z = 0.0f;
        local = ((rglMat3 &)agent.input->frame).transform_to_parent(velocity);
        speed = agent.get_shoot_speed();
    }
    rglVec3 dir = direction;
    dir.normalize();
    float dot = local.y * dir.y + local.x * dir.x + local.z * dir.z;
    rglVec3 shot;
    shot.x = dot * dir.x + (local.x - dot * dir.x) * 0.1f + dir.x * speed;
    shot.y = dir.y * speed + (dot * dir.y + (local.y - dot * dir.y) * 0.1f);
    shot.z = dir.z * speed + (dot * dir.z + (local.z - dot * dir.z) * 0.1f);
    float length = shot.normalize();
    int missile_no = add_missile_aux(flag, position, shot, direction, item1, item2, agent_no, length, -1);
    if ((unsigned)(basic_game.mode - 2) <= 1)
    {
        MPL_event event;
        network_manager.get_create_new_missile_event(event, missile_no);
        ((Server_network *)((char *)&network_manager + 0xf0))->broadcast_event_to_players_on_map(event);
    }
    return missile_no;
}

// One loaded skybox: the ambient colour at 0x140 and its additive twin at 0x150.
struct Skybox_entry
{
    char pad_0[0x140];
    float f_140;
    float f_144;
    float f_148;
    char pad_14c[0x150 - 0x14c];
    float f_150;
    float f_154;
    float f_158;
};
extern Skybox_entry *skyboxes;

// WBRE_EQUIV _ZN7Mission25add_particle_system_burstEiRK15rglMatrix_framei: the target keeps transformed axes in stack slots and stores them after all four calls; GCC here writes each directly to the particle system. Identical calls, distance/density guards and field writes
// Creates a burst particle system of the given kind at the frame and returns
// it; distant bursts above the sea get the skybox ambient colour and half the
// requested count, and kinds with the per-system flag always spawn.
rglParticle_system *Mission::add_particle_system_burst(int kind, rglMatrix_frame const &frame, int count)
{
    rglScene *sc = scene;
    rglParticle_system *ps;
    char *systems = (char *)psys_manager.systems;
    if ((*(unsigned char *)(systems + (long)kind * 0x1e0 + 0x9a) & 2) != 0)
    {
        float dx = frame.o.x - sc->m_at_0x3c0.x;
        float dy = frame.o.y - sc->m_at_0x3c0.y;
        float dz = frame.o.z - sc->m_at_0x3c0.z;
        if (dx * dx + dy * dy + dz * dz > 625.0f)
        {
            float density = *(float *)(systems + (long)kind * 0x1e0 + 0x32c);
            if (!(density > 0.0f))
                return 0;
            ps = sc->get_empty_burst_particle_system();
            rglVec3 zero;
            zero.x = 0.0f;
            zero.y = 0.0f;
            zero.z = 0.0f;
            psys_manager.fill_particle_system_instance(ps, kind + 1, zero);
            count = count / 2;
            goto done;
        }
    }
    {
        ps = sc->get_empty_burst_particle_system();
        rglVec3 zero;
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        psys_manager.fill_particle_system_instance(ps, kind, zero);
    }
done:
    rglVec3 a = frame.transform_to_parent(ps->m_178);
    rglVec3 c = ((rglMat3 &)frame).transform_to_parent(ps->m_168);
    rglVec3 b = ((rglMat3 &)frame).transform_to_parent(ps->m_158);
    rglVec3 d = ((rglMat3 &)frame).transform_to_parent(ps->m_148);
    ps->m_108 = d;
    ps->m_118 = b;
    ps->m_128 = c;
    ps->m_138 = a;
    if (ps->m_entity && (((unsigned char *)ps->m_entity)[0xb0] & 0x40))
    {
        Skybox_entry *sky = (Skybox_entry *)((char *)skyboxes + (long)skybox_no * 0x170);
        ps->f_f4 = sky->f_148 * 0.3f + sky->f_158;
        ps->f_f0 = sky->f_144 * 0.3f + sky->f_154;
        ps->f_ec = sky->f_140 * 0.3f + sky->f_150;
    }
    ps->m_flags &= ~1u;
    ps->m_0x1b4 = count;
    ps->m_0x1b0 = count;
    ps->m_0x1b8 = 0;
    return ps;
}

// WBRE_EQUIV _ZN7Mission20store_last_key_pressEv: block layout of the unrolled Game_keys::clicked differs (the flag is set late in the original)
void Mission::store_last_key_press()
{
    if (game_keys.clicked(0))
        last_key_press = 0;
    else if (game_keys.clicked(1))
        last_key_press = 1;
    else if (game_keys.clicked(2))
        last_key_press = 2;
    else if (game_keys.clicked(3))
        last_key_press = 3;
}

// Physics body of the battle scene's terrain/borders (set up by setup_battle_scene).
struct Module_ini_options
{
    char pad_0[0x184];
    int use_fire_orders; // 0x184 fire orders replace hold-fire orders
    char pad_188[0x234 - 0x188];
    float m_234; // 0x234 crush-through damage ratio threshold
};
extern Module_ini_options module_ini_options;

static void *battle_scene_body;

// WBRE_EQUIV _ZN7Mission19clear_agent_actionsEv: target keeps the count in edx (reloading agents.num on one path) and computes the slot as chunk + (i&15)*0x94c0 in two steps, ours folds it into a base+index+disp load (166 vs 188 bytes); identical scan, clear and loop order
// Clears every agent's action/flag state.
void Mission::clear_agent_actions()
{
    for (int i = agents.first(); i < agents.num; agents.next(i))
    {
        agents[i].agent_flags_lo = 0;
        agents[i].agent_flags_hi = 0;
    }
}

void Mission::clear_mission_physics()
{
    for (int i = agents.first(); i < agents.num; agents.next(i))
        agents[i].physics_entity = 0;
    if (scene)
    {
        for (std::vector<rglEntity *>::iterator it = scene->m_static_entities.begin();
             it < scene->m_static_entities.end(); ++it)
            if (*it && (*it)->physics_entity)
                (*it)->physics_entity = 0;
    }
    if (battle_scene_body)
        battle_scene_body = 0;
}

// Whether a living agent stands on the given scene prop instance.
// WBRE_EQUIV _ZN7Mission43check_scene_prop_instance_has_someone_on_itERKi: the original moves the static-entity search out of line and shares one owner check after both searches (325 vs 323 bytes)
bool Mission::check_scene_prop_instance_has_someone_on_it(const int &instance_no)
{
    for (int i = agents.first(); i < agents.num; agents.next(i))
    {
        Agent &agent = agents[i];
        if (!agent.is_alive())
            continue;
        int entity_no = agent.ground_quad->entity_id;
        if (entity_no < 0)
            continue;
        rglEntity *e = cur_mission->scene->get_entity_with_index(entity_no);
        if (e && e->owner_type == 12 && e->owner_no == instance_no)
            return true;
    }
    return false;
}

// Whether the given agent is alive and stands on the given scene prop instance.
// WBRE_EQUIV _ZN7Mission41check_scene_prop_instance_has_agent_on_itERKiS1_: entity search layout (static loop / duplicated dynamic-loop entry), 179 vs 227 bytes
bool Mission::check_scene_prop_instance_has_agent_on_it(const int &instance_no, const int &agent_no)
{
    Agent &agent = agents[agent_no];
    if (!agent.is_alive())
        return false;
    int entity_no = agent.ground_quad->entity_id;
    if (entity_no < 0)
        return false;
    rglEntity *e = cur_mission->scene->get_entity_with_index(entity_no);
    if (e && e->owner_type == 12)
        return e->owner_no == instance_no;
    return false;
}

// WBRE_EQUIV _ZN7Mission36get_hold_fire_order_from_group_classERKiS1_: team address should be ((team + 0x537) << 5) + 0x10, not folded into one displacement, 126 vs 138 bytes
// The fire order of a team's group as -1 hold fire, 0 none, 1 fire at will.
int Mission::get_hold_fire_order_from_group_class(const int &team_no, const int &group_class)
{
    if (module_ini_options.use_fire_orders)
    {
        int i = group_class < 9 ? group_class : 0;
        int order = teams[team_no].groups[i].fire_order;
        if (order != 0)
        {
            int hold = order == 1;
            return hold - 1;
        }
        return 1;
    }
    int i = group_class < 9 ? group_class : 0;
    int order = teams[team_no].groups[i].hold_fire;
    if (order == 0)
        return 0;
    return order == 1 ? 1 : -1;
}

// WBRE_EQUIV _ZN7Mission65is_there_a_listening_group_class_whose_fire_order_is_fire_at_willEv: nested loop induction and register allocation differ (309 vs 312 bytes), same guard/count/clamp/field logic
// Whether some group of the player's team listens to a leader whose group
// has a fire-at-will order.
bool Mission::is_there_a_listening_group_class_whose_fire_order_is_fire_at_will()
{
    if (!cur_mission->agents.is_valid(cur_mission->player_agent_no))
        return false;
    int group_class = cur_mission->agents[player_agent_no].group_no_client;
    if (basic_game.mode == 0)
    {
        if ((unsigned)group_class >= 8)
            group_class = 7;
    }
    else if ((unsigned)group_class >= 0xfb)
        group_class = 0xfa;
    Group_orders *groups = teams[group_class].groups;
    Group_orders *groups_end = teams[group_class].groups_end;
    long num_groups = cur_mission->teams[group_class].groups_end - cur_mission->teams[group_class].groups;
    if (!num_groups)
        return false;
    for (long i = 0; i != num_groups; i++)
    {
        Group_orders *group = &groups[i];
        if (group->field_0 == -1)
            continue;
        for (long j = 0; j != groups_end - groups; j++)
        {
            if (groups[j].field_0 == group->field_0 && groups[j].fire_order == 1)
                return true;
        }
    }
    return false;
}

template void rglStable_vector<Agent>::next(int &id);
template void rglStable_vector<Mission_object>::next(int &id);
template rglStable_vector<Agent>::~rglStable_vector();
template rglStable_vector<Mission_object>::~rglStable_vector();

void Mission::set_player_horse_position_client(int agent_no)
{
    set_player_position_client(agent_no);
}

// Base action ids for the module's actions 0x136..0x17f (-1: none).
static const short base_action_map[74] = {
    310, 310, 310, 310, 310, -1,  -1,  -1,  -1,  319, 319, 319, 319, 319, 324, 324, 324, 324, 324,
    329, 329, 329, 329, 329, 334, 334, 334, 334, 334, 339, 339, 339, 339, 339, 344, 344, 344, 344,
    344, 349, 349, 349, 349, 349, 354, 354, 354, 354, 354, 359, 359, 359, 359, 359, 364, 364, 364,
    364, 364, 369, 369, 369, 369, 369, 374, 374, 374, 374, 374, 379, 379, 379, 379, 379,
};

// WBRE_EQUIV _ZNK7Mission15get_base_actionEi: .rodata table address differs (the original indexes the shared
// module table at 0x14343c0 directly, so only the reloc differs)
int Mission::get_base_action(int action_no) const
{
    int i = action_no - 0x136;
    int result = -1;
    if ((unsigned)i <= 0x49)
        result = base_action_map[i];
    return result;
}

// WBRE_EQUIV _ZNK7Mission30check_defend_action_blocks_dirEii: target folds the four id triples into range+bitmask tests (movabs 0x10000100001 / bt) over the base-action table, ours keeps the plain equality chains (151 vs 194 bytes); same table lookup and same dir results
// Whether the defend action `action_no` blocks an attack arriving from `dir`
// (0 front, 1/2 sides, 3 back); true for every action when it is the block-all one.
bool Mission::check_defend_action_blocks_dir(int action_no, int dir) const
{
    int base = get_base_action(action_no);
    if (base == 0x13f)
        return true;
    if (base == 0x149 || base == 0x159 || base == 0x171)
        return dir == 3;
    if (base == 0x153 || base == 0x163 || base == 0x17b || base == 0x14e || base == 0x15e || base == 0x176)
        return dir == 1 || dir == 2;
    if (base == 0x144 || base == 0x154 || base == 0x16c)
        return dir == 0;
    return false;
}

int Mission::get_gap_distance_from_group_class(const int &team_no, const int &group_class)
{
    int i = group_class < 9 ? group_class : 0;
    Group_orders *g = *(Group_orders **)((char *)this + ((long)team_no + 0x537) * 32 + 16);
    return g[i].gap_distance;
}

// WBRE_EQUIV _ZN7Mission29update_last_control_record_dtERKf: layout of the 0x118-stride record array conflicts with member offsets 0x53bd0/0x53bd4
void Mission::update_last_control_record_dt(const float &dt)
{
    int sum = m_53bd0 + m_53bd4;
    int idx = (sum % 0x400 + 0x3ff) & 0x3ff;
    *(float *)((char *)this + 0xdbfc + (unsigned)idx * 0x118) = dt;
}

// WBRE_EQUIV _ZN7Mission29update_player_control_recordsEv: target coalesces the contiguous player/mount field ranges into qword stack stores while GCC keeps them in xmm registers before the final record copy; identical field capture, ring trimming and indexing
void Mission::update_player_control_records()
{
    int count = m_53bd4;
    if (count > 0x80)
    {
        int start = m_53bd0;
        while (count > 0x80)
        {
            count--;
            start = (start + 1) % 0x400;
        }
        m_53bd0 = start;
        m_53bd4 = 0x80;
        count = 0x80;
    }
    if (player_agent_no < 0)
        return;
    Agent *player = &agents[player_agent_no];
    Agent *mount = player;
    if (player->horse_agent_no >= 0)
        mount = &agents[player->horse_agent_no];
    if (!mount->input)
        return;

    Player_control_record record = {};
    record.type = mount->type;
    record.look_yaw_extra = player->look_yaw_extra;
    record.look_dir_x = player->look_dir.x;
    record.look_dir_y = player->look_dir.y;
    record.look_dir_z = player->look_dir.z;
    record.look_dir_w = player->look_dir.w;
    record.look_turn_rate = player->look_turn_rate;
    record.look_turn_time = player->look_turn_time;
    record.agent_flags_lo = player->agent_flags_lo;
    record.agent_flags_hi = player->agent_flags_hi;
    record.face_look_dir = player->face_look_dir;
    record.anim_record_agent = anim_record_agent;
    record.kick_vel_x = mount->kick_vel_x;
    record.kick_vel_y = mount->kick_vel_y;
    record.face_angle = mount->face_angle;
    record.position = player->position;
    record.field_9258 = mount->field_9258;
    record.integrate_flag = *(int *)&mount->integrate_flag;
    record.gait_flags = mount->gait_flags;
    record.ground_quad = mount->ground_quad;
    record.input_frame = mount->input->frame;
    record.position_delta = mount->position_delta;
    record.vel = mount->vel;
    record.pos_vel = mount->pos_vel;
    record.field_2a0 = mount->field_2a0;
    record.field_2a4 = mount->field_2a4;
    record.integrate_dt =
        (int)(rgl_cur_msec[mount->integrate_timer_type] - (unsigned long)mount->integrate_msec);
    record.field_9310_dt = (int)(rgl_cur_msec[mount->field_9310] - (unsigned long)mount->field_9318);
    record.action_slot0_state = mount->action_slot[0].state;
    record.action_slot0_field8 = mount->action_slot[0].field_08;
    record.action_slot0_action_id = mount->action_slot[0].action_id;
    record.action_slot1_state = mount->action_slot[1].state;
    float blend = 0.0f;
    rglSkeleton *skeleton = mount->input->skeleton;
    if (skeleton->num_anim_channels > 1)
        blend = skeleton->pose->blend;
    record.pose_blend = blend;
    record.equipment_weight = (int)mount->equipment_weight;
    record.rider_agent_no = mount->rider_agent_no;
    record.field_9450 = mount->field_9450;
    record.turn_rate_limit = mount->turn_rate_limit;
    record.turn_blend = mount->turn_blend;

    int index = (count + m_53bd0) % 0x400;
    memcpy(&player_control_records[index], &record, 0x114);
    m_53bd4 = count + 1;
}

static const int order_map[8] = {2, 0, 1, 11, 14, 0, 0, 0};

// WBRE_EQUIV _ZN7Mission31add_new_player_animation_recordEiRKiS1_: identical logic; the this+0x59d00 pointer load is scheduled into r10 before the % 0x400's cdq in the target but ours defers it to rdx after the cdq (179 vs 170 bytes)
// Appends the player's animation state to the record ring, dropping the oldest
// entries once it is full. The ring holds 0x400 slots; start/count track the
// oldest live entry and how many are in use.
void Mission::add_new_player_animation_record(int action, const int &a, const int &b)
{
    int count = anim_record_count;
    if (count > 128)
    {
        int start = anim_record_start;
        do
        {
            count--;
            start = (start + 1) % 0x400;
        } while (count != 128);
        anim_record_start = start;
        anim_record_count = 128;
        count = 128;
    }
    if (player_agent_no >= 0)
    {
        int start = anim_record_start;
        int va = a;
        int vb = b;
        Agent *p = anim_record_agent;
        Player_animation_record &r = player_animation_records[(start + count) % 0x400];
        r.agent = p;
        r.field_8 = va;
        r.field_c = action;
        r.field_10 = vb;
        anim_record_count = count + 1;
    }
}

// WBRE_EQUIV _ZN7Mission26get_order_from_group_classERKiS1_: .rodata table address differs
int Mission::get_order_from_group_class(const int &team_no, const int &group_class)
{
    int i = group_class < 9 ? group_class : 0;
    Group_orders *g = *(Group_orders **)((char *)this + ((long)team_no + 0x537) * 32 + 16);
    unsigned v = (unsigned)g[i].field_4;
    int result = -1;
    if (v < 5)
        result = order_map[v];
    return result;
}

static const int riding_order_map[8] = {0, 1, 2, 0, 2, 0, 1, 11};

// WBRE_EQUIV _ZN7Mission33get_riding_order_from_group_classERKiS1_: .rodata table address differs
int Mission::get_riding_order_from_group_class(const int &team_no, const int &group_class)
{
    int i = group_class < 9 ? group_class : 0;
    Group_orders *g = *(Group_orders **)((char *)this + ((long)team_no + 0x537) * 32 + 16);
    unsigned v = (unsigned)g[i].field_8;
    int result = -1;
    if (v < 3)
        result = riding_order_map[v];
    return result;
}

static const int blunt_order_map[8] = {2, 3, 1, 0, 0, 1, 2, 0};

// WBRE_EQUIV _ZN7Mission49get_use_only_blunt_weapons_order_from_group_classERKiS1_: .rodata table address differs
int Mission::get_use_only_blunt_weapons_order_from_group_class(const int &team_no, const int &group_class)
{
    int i = group_class < 9 ? group_class : 0;
    Group_orders *g = *(Group_orders **)((char *)this + ((long)team_no + 0x537) * 32 + 16);
    unsigned v = (unsigned)g[i].field_c;
    int result = -1;
    if (v < 4)
        result = blunt_order_map[v];
    return result;
}

// Sets the group's weapon mode to blunt-only (field_c 3) or off-blunt (2),
// rescanning the agents only when the blunt state actually changes.
// WBRE_EQUIV _ZN7Mission26set_use_only_blunt_weaponsERKiS1_S1_: the target hoists both use_blunt-derived values (the != 0 test and the sbb/not/add field_c encoding) above the group-pointer math and keeps the old==2 test in flags across the field_c store, while GCC interleaves them differently; identical field_c update, change guard, mode/num guards and agent scan
void Mission::set_use_only_blunt_weapons(const int &team_no, const int &group_class, const int &use_blunt)
{
    Group_orders *g = *(Group_orders **)((char *)this + ((long)team_no + 0x537) * 32 + 16);
    bool was_blunt = g[group_class].field_c == 2;
    g[group_class].field_c = use_blunt == 0 ? 3 : 2;
    if (was_blunt == (use_blunt != 0))
        return;
    if (basic_game.mode == 1)
        return;
    int i = 0;
    while (i < agents.num && !agents[i].valid)
        i++;
    for (; i < agents.num;)
    {
        Agent &agent = agents[i];
        if (agent.status == 1)
        {
            unsigned int cls = (unsigned)agent.group_no_client;
            if (basic_game.mode == 0)
            {
                if (cls > 7)
                    cls = 7;
            }
            else if (cls > 0xfa)
                cls = 0xfa;
            if (team_no == cls)
            {
                if (agent.get_class() == group_class)
                {
                    if (agent.no != cur_mission->player_agent_no && agent.controller == 1)
                    {
                        agent.weapon_mode = 0;
                        agent.weapon_mode_dirty = true;
                        agent.ai_state_timer = 0.0f;
                    }
                }
            }
        }
        i++;
        while (i < agents.num && !agents[i].valid)
            i++;
    }
}

// WBRE_EQUIV _ZN7Mission26set_use_only_melee_weaponsERKiS1_: loop bound is re-read from agents.num in the target (r8d reloaded after get_class) where GCC keeps it in a different register, changing the scan/skip layout (422 vs 419 bytes); identical search and field updates
void Mission::set_use_only_melee_weapons(const int &team_no, const int &group_class)
{
    Group_orders *g = *(Group_orders **)((char *)this + ((long)team_no + 0x537) * 32 + 16);
    g[group_class].field_c = 0;
    if (basic_game.mode == 1)
        return;
    int i = 0;
    while (i < agents.num && !agents[i].valid)
        i++;
    for (; i < agents.num;)
    {
        Agent &agent = agents[i];
        if (agent.status == 1)
        {
            unsigned int cls = (unsigned)agent.group_no_client;
            if (basic_game.mode == 0)
            {
                if (cls > 7)
                    cls = 7;
            }
            else if (cls > 0xfa)
                cls = 0xfa;
            if (team_no == cls)
            {
                if (agent.get_class() == group_class)
                {
                    if (agent.no != cur_mission->player_agent_no && agent.controller == 1)
                    {
                        agent.weapon_mode = 0;
                        agent.weapon_mode_dirty = true;
                        agent.ai_state_timer = 0.0f;
                    }
                }
            }
        }
        i++;
        while (i < agents.num && !agents[i].valid)
            i++;
    }
}

// WBRE_EQUIV _ZN7Mission27set_use_only_ranged_weaponsERKiS1_: loop bound is re-read from agents.num in the target (r8d reloaded after get_class) where GCC keeps it in a different register, changing the scan/skip layout (422 vs 419 bytes); identical search and field updates
void Mission::set_use_only_ranged_weapons(const int &team_no, const int &group_class)
{
    Group_orders *g = *(Group_orders **)((char *)this + ((long)team_no + 0x537) * 32 + 16);
    g[group_class].field_c = 1;
    if (basic_game.mode == 1)
        return;
    int i = 0;
    while (i < agents.num && !agents[i].valid)
        i++;
    for (; i < agents.num;)
    {
        Agent &agent = agents[i];
        if (agent.status == 1)
        {
            unsigned int cls = (unsigned)agent.group_no_client;
            if (basic_game.mode == 0)
            {
                if (cls > 7)
                    cls = 7;
            }
            else if (cls > 0xfa)
                cls = 0xfa;
            if (team_no == cls)
            {
                if (agent.get_class() == group_class)
                {
                    if (agent.no != cur_mission->player_agent_no && agent.controller == 1)
                    {
                        agent.weapon_mode = 0;
                        agent.weapon_mode_dirty = true;
                        agent.ai_state_timer = 0.0f;
                    }
                }
            }
        }
        i++;
        while (i < agents.num && !agents[i].valid)
            i++;
    }
}

// WBRE_EQUIV _ZN7Mission13set_hold_fireERKiS1_S1_: target clamps the client group class with a branch (cmovae) where GCC uses cmovbe and keeps the option-1 scan bound in a different register; identical fire-order encoding and agent scans
void Mission::set_hold_fire(const int &team_no, const int &group_class, const int &hold_fire)
{
    Group_orders *g = *(Group_orders **)((char *)this + ((long)team_no + 0x537) * 32 + 16);
    if (module_ini_options.use_fire_orders)
    {
        if (hold_fire == 0)
        {
            g[group_class].fire_order = 1;
        }
        else if (hold_fire == 1)
        {
            g[group_class].fire_order = 0;
            if (basic_game.mode != 1)
            {
                int i = 0;
                while (i < agents.num && !agents[i].valid)
                    i++;
                for (; i < agents.num;)
                {
                    Agent &agent = agents[i];
                    unsigned int cls = (unsigned)agent.group_no_client;
                    if (basic_game.mode == 0)
                    {
                        if (cls > 7)
                            cls = 7;
                    }
                    else if (cls > 0xfa)
                        cls = 0xfa;
                    if (team_no == cls && agent.get_class() == group_class && agent.type == 0 &&
                        agent.status == 1)
                    {
                        vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
                        int r = (int)((vc_rand_seed >> 16) & 0x7fff) % 15817;
                        agent.field_8bb0 =
                            rgl_cur_msec[agent.field_8ba8] - (int)((0.3f - (float)r / 15817.0f) * 100000.0f);
                    }
                    agents.next(i);
                }
            }
        }
        else if (hold_fire == 2)
        {
            g[group_class].fire_order = 0;
        }
        return;
    }

    g[group_class].hold_fire = hold_fire;
    if (basic_game.mode == 1)
        return;
    int i = 0;
    while (i < agents.num && !agents[i].valid)
        i++;
    for (; i < agents.num;)
    {
        Agent &agent = agents[i];
        if (agent.status == 1)
        {
            unsigned int cls = (unsigned)agent.group_no_client;
            if (basic_game.mode == 0)
            {
                if (cls > 7)
                    cls = 7;
            }
            else if (cls > 0xfa)
                cls = 0xfa;
            if (team_no == cls)
            {
                if (agent.get_class() == group_class)
                {
                    if (agent.no != cur_mission->player_agent_no && agent.controller == 1)
                    {
                        agent.weapon_mode = 0;
                        agent.weapon_mode_dirty = true;
                        agent.ai_state_timer = 0.0f;
                    }
                }
            }
        }
        i++;
        while (i < agents.num && !agents[i].valid)
            i++;
    }
}

// WBRE_EQUIV _ZNK7Mission34check_defend_dir_blocks_attack_dirERKiS1_: register allocation differs (ecx/eax vs target eax/edx), block order differs
bool Mission::check_defend_dir_blocks_attack_dir(const int &defend_dir, const int &attack_dir) const
{
    if (defend_dir == 5)
        return true;
    if (attack_dir == 2)
    {
        if (defend_dir == 1)
            return true;
    }
    else if (attack_dir == 1)
    {
        if (defend_dir == 2)
            return true;
    }
    else if (attack_dir == 3)
        return defend_dir == 3;
    return (defend_dir | attack_dir) == 0;
}

// Campaign map terrain used by calculate_region_counts: one 0x90-byte face per
// map quad, carrying its region index (0..15) and centre position.
struct Region_map_face
{
    char pad_0[0x24];
    int region; // 0x24
    char pad_28[0x74 - 0x28];
    float x; // 0x74
    float y; // 0x78
    char pad_7c[0x90 - 0x7c];
};
struct Region_map_mesh
{
    char pad_0[0x18];
    Region_map_face *faces;     // 0x18
    Region_map_face *faces_end; // 0x20
};
struct Region_map_scene
{
    char pad_0[0x130];
    Region_map_mesh *mesh; // 0x130
};

// Per-region weights of the map faces around the player's party: 0.2 when the
// campaign map is not loaded, otherwise 10 / max(distance^2, 1) for every
// face within 18 units of the party.
// WBRE_EQUIV _ZN7Mission23calculate_region_countsEPf: 0.2-fill loop unrolling (1 vs 2 stores per iteration) and main-loop register allocation differ; identical logic
void Mission::calculate_region_counts(float *counts)
{
    for (int i = 0; i < 16; i++)
        counts[i] = 0.0f;

    Party &party = cur_game->parties[cur_game->main_party];
    Region_map_scene *map = (Region_map_scene *)basic_game.map_scene;
    if (!map)
    {
        for (int i = 0; i < 16; i++)
            counts[i] = 0.2f;
        return;
    }

    Region_map_face *face = map->mesh->faces;
    Region_map_face *end = map->mesh->faces_end;
    if (face < end)
    {
        float px = party.map_pos_x;
        float py = party.map_pos_y;
        do
        {
            float dx = face->x - px;
            float dy = face->y - py;
            float d = dx * dx + dy * dy;
            if (d < 1.0f)
                d = 1.0f;
            if (d < 324.0f)
            {
                unsigned region = face->region;
                if (region <= 15)
                    counts[region] += 10.0f / d;
            }
            face++;
        } while (face < end);
    }
}

// Whether an incoming blow is strong enough to crush through the weapon the
// attacker holds up to block it.
// WBRE_EQUIV _ZN7Mission31check_attack_crush_trough_blockERKiS1_RK4ItemP7MissileR4BlowR10Attack_rec: GCC folds the target's redundant `type != 7` branch into the type 3/4 test and picks the opposite branch polarity for the damage doubling and fallback item tests; identical logic
bool Mission::check_attack_crush_trough_block(const int &victim_no, const int &attacker_no, const Item &item,
                                              Missile *missile, Blow &blow, Attack_rec &attack)
{
    float strength = blow.damage * 0.02f;
    float mult = 2.0f;
    if (blow.damage_type != 0)
        mult = 3.0f;
    strength *= mult;
    if (blow.item_kind >= 0)
    {
        const Item_kind &k = item_kinds[blow.item_kind];
        int type = k.properties & 0xff;
        if ((unsigned)(type - 3) < 2)
            strength += strength;
        if (!(k.properties & 0x100000000ull))
            strength = 0.0f;
        strength = strength * ((k.weight + 4.0f) / 5.0f);
    }
    if (attack.speed > 1.25f)
        strength *= 1.3f;
    if (attack.dir == 0)
        strength *= 0.5f;
    Agent &attacker = agents[(unsigned)attacker_no];
    int w = attacker.get_weapon_item(1).item_id;
    float resist;
    if (w < 0)
    {
        w = attacker.get_weapon_item(0).item_id;
        if (w < 0)
        {
            resist = 1.0f;
            goto divide;
        }
    }
    {
        const Item_kind &k = item_kinds[w];
        int type = k.properties & 0xff;
        resist = k.weight * 0.2f + 5.0f;
        if (type == 3 || type == 4)
            resist *= 1.2f;
    }
divide:
    return strength / resist > module_ini_options.m_234;
}

static float mission_swing_ramp(float p, float lo, float mid, float high_start, float high_end)
{
    if (p < lo)
        return 0.0f;
    if (p < mid)
    {
        float t = (p - lo) / (mid - lo);
        if (t < 0.0f)
            return 0.0f;
        if (t >= 1.0f)
            return 1.0f;
        return t;
    }
    if (!(p > high_start)) // unordered (NaN progress) also saturates to 1
        return 1.0f;
    float t = (p - high_end) / (high_start - high_end);
    if (t < 0.0f)
        return 0.0f;
    if (t >= 1.0f)
        return 1.0f;
    return t;
}

// WBRE_EQUIV _ZNK7Mission15get_swing_powerERKiS1_b: register allocation and block layout of the shared piecewise ramp differ; identical bounds checks, normalize alignment and constants
float Mission::get_swing_power(const int &agent_no, const int &target_agent_no, bool flag) const
{
    if (agent_no < 0)
        return 1.0f;
    if (agents[(unsigned)agent_no].is_charging())
        return 1.0f;
    int dir = agents[(unsigned)agent_no].attack_dir;
    float p = agents[(unsigned)agent_no].action_slot[1].progress;
    float lo, mid, high_start, high_end;
    if (flag < (dir == 3))
    {
        lo = 0.3f;
        mid = 0.45f;
        high_start = 1.0f;
        high_end = 0.9f;
    }
    else if (dir == 0 || (flag && dir == 3))
    {
        lo = 0.0f;
        mid = 0.45f;
        high_start = 0.7f;
        high_end = 0.85f;
    }
    else if (agents[(unsigned)agent_no].horse_agent_no < 0 && target_agent_no >= 0 &&
             target_agent_no < agents.num_allocated && agents[(unsigned)target_agent_no].valid)
    {
        rglVec2 d;
        d.x = agents[(unsigned)target_agent_no].position.x - agents[(unsigned)agent_no].position.x;
        d.y = agents[(unsigned)target_agent_no].position.y - agents[(unsigned)agent_no].position.y;
        d.normalize();
        p = agents[(unsigned)agent_no].facing.x * d.x + agents[(unsigned)agent_no].facing.y * d.y;
        lo = 0.05f;
        mid = 0.55f;
        high_start = 1.0f;
        high_end = 0.9f;
    }
    else
    {
        lo = 0.2f;
        mid = 0.45f;
        high_start = 0.7f;
        high_end = 0.9f;
    }
    return mission_swing_ramp(p, lo, mid, high_start, high_end);
}

// tableau_manager's scene list: the tail fields the troop spawn reads.
struct Scene_tail_fields
{
    char pad_0[0x3f8];
    int field_3f8;
    int field_3fc;
    int field_400;
};

// tableau_manager's std::vector<rglScene*> at 0x18.
class Tableau_manager
{
  public:
    char pad_0[0x18];
    rglScene **data_begin; // 0x18
    rglScene **data_end;   // 0x20
};

extern Tableau_manager tableau_manager;

// WBRE_EQUIV _ZN7Mission33add_troop_or_horse_to_cur_tableauEiiRK15rglMatrix_frameRKiS4_: GCC keeps the vector end in r10 and folds begin[count-1] to end[-1] (147B vs 151B, inverted branch polarity); identical load, size test and call
void Mission::add_troop_or_horse_to_cur_tableau(int troop_no, int kind_no, rglMatrix_frame const &frame,
                                                int const &a, int const &b)
{
    rglScene **begin = tableau_manager.data_begin;
    rglScene **end = tableau_manager.data_end;
    long count = end - begin;
    if (count != 0)
    {
        rglScene *scene = *reinterpret_cast<rglScene **>(reinterpret_cast<char *>(begin) + (count - 1) * 8);
        Scene_tail_fields *fields = reinterpret_cast<Scene_tail_fields *>(scene);
        rglMeta_mesh *meshes[29];
        add_troop_or_horse_to_scene(scene, troop_no, kind_no, frame, a, b, meshes, fields->field_3f8,
                                    fields->field_3fc, &fields->field_400);
    }
}

// WBRE_EQUIV _ZN7Mission14create_ai_meshEv: target moves the LOD clamp block out of line (jne to +0x90) and inverts the mask test (je); identical clamp arithmetic, calls and offsets
void Mission::create_ai_mesh()
{
    if ((cur_game->sites[scene_no].flags & 0x100) == 0)
        return;
    int lod = 3;
    unsigned int mask = ((unsigned int)_rgl_two_to_the_power_table[2] - 1) & terrain_gen.key_14;
    if (mask != 0)
        lod = 3 - ((mask - 1) < 3);
    ai_mesh.build_from_terrain_map(scene->m_terrain_map, lod);
    ai_mesh.build_face_mesh(*ai_mesh_face);
    ai_mesh.build_edge_mesh(*ai_mesh_edge);
    ai_mesh.build_vertex_mesh(*ai_mesh_vertex);
}

// Issues an order to the group whose leader is agent_no.
// WBRE_EQUIV _ZN7Mission20issue_order_to_groupERKiS1_: the group clamps compile to branches with out-of-line stores here while the target uses cmovae, and the group-scan local layout differs (the -1 message value gets its own stack slot); the count compare keeps the target's unsigned pointer-division semantics; identical team clamp, group scan, calls and display guard
// Builds the editor's marker entities (the AI-mesh visualisation entity and
// the water-level quad marking the edited entity) and shows the mouse.
// The three AI meshes share one material: the binary stores it with the mesh's
// own setter (refcount + face-data-id update) rather than a bare field write.
// WBRE_EQUIV _ZN7Mission15enter_edit_modeEv: identical add_entity/set_radius/new rglMesh/get_material/push_back/compute_radius/build_*/add_vertex/add_face_corner/add_face sequence, ±1000/water_level vertex constants, 0x663333ff corner colour and f_2cc/f_2ec/f_170 stores; only codegen differs -- GCC gives the function a 0xe8 frame against the target's 0xd8, keeps the rglString temporaries in registers and inlines the vector push_back fast path the target calls out of line
void Mission::enter_edit_mode()
{
    if (!edit_marker_entity)
    {
        edit_marker_entity = scene->add_entity(9);
        edit_marker_entity->set_radius(100000.0f, true);
        ai_mesh_vertex = new rglMesh();
        ai_mesh_edge = new rglMesh();
        ai_mesh_face = new rglMesh();
        // The target stores the material with a bare field write (no refcount
        // update); the name's scope ends right after the first store.
        {
            rglString name("vertex_color_blend_mat");
            ai_mesh_vertex->material = rgl_rm.get_material(name);
        }
        ai_mesh_edge->material = ai_mesh_vertex->material;
        ai_mesh_face->material = ai_mesh_vertex->material;
        edit_marker_entity->meshes.push_back(ai_mesh_vertex);
        edit_marker_entity->compute_radius();
        edit_marker_entity->meshes.push_back(ai_mesh_edge);
        edit_marker_entity->compute_radius();
        edit_marker_entity->meshes.push_back(ai_mesh_face);
        edit_marker_entity->compute_radius();
        ai_mesh.build_face_mesh(*ai_mesh_face);
        ai_mesh.build_edge_mesh(*ai_mesh_edge);
        ai_mesh.build_vertex_mesh(*ai_mesh_vertex);
        edit_marker_entity->set_radius(100000.0f, true);
        edit_marker_entity->f_170 = false;
    }
    if (!edit_entity)
    {
        edit_entity = scene->add_entity(9);
        edit_mesh = new rglMesh();
        // The target stores the material with a bare field write; the name's
        // scope ends right after the store, before push_back.
        {
            rglString name("vertex_color_blend_mat");
            edit_mesh->material = rgl_rm.get_material(name);
        }
        edit_entity->meshes.push_back(edit_mesh);
        edit_entity->compute_radius();
        rglTrueVec3 v;
        v.z = water_level;
        v.x = -1000.0f;
        v.y = -1000.0f;
        int i0 = edit_mesh->add_vertex(v);
        v.x = 1000.0f;
        int i1 = edit_mesh->add_vertex(v);
        v.y = 1000.0f;
        int i2 = edit_mesh->add_vertex(v);
        v.x = -1000.0f;
        int i3 = edit_mesh->add_vertex(v);
        rglVec2 uv = {0.0f, 0.0f};
        unsigned int color = 0x663333ff;
        unsigned int flag = 0;
        edit_mesh->add_face_corner(i0, uv, color, v, flag);
        edit_mesh->add_face_corner(i1, uv, color, v, flag);
        edit_mesh->add_face_corner(i2, uv, color, v, flag);
        edit_mesh->add_face_corner(i3, uv, color, v, flag);
        edit_mesh->add_face(i0, i1, i2);
        edit_mesh->add_face(i0, i2, i3);
        edit_mesh->f_2cc = true;
        edit_mesh->f_2ec = true;
        edit_entity->set_radius(100000.0f, true);
        edit_entity->f_170 = true;
    }
    rgl_window_manager.set_mouse_visible(true);
    if (cur_mission->player_agent_no >= 0)
        cur_mission->agents[cur_mission->player_agent_no].show_head();
}

void Mission::issue_order_to_group(int const &agent_no, int const &order)
{
    Agent &agent = agents[(unsigned)agent_no];
    int team = agent.group_no_client;
    if (basic_game.mode == 0)
    {
        if ((unsigned)team > 7)
            team = 7;
    }
    else if ((unsigned)team > 0xfa)
        team = 0xfa;
    if (basic_game.mode != 1)
        agent.clear_agent_special_classes_with_leader();
    int group_class = 0;
    for (; group_class < (unsigned long)(teams[team].groups_end - teams[team].groups); group_class++)
    {
        if (teams[team].groups[group_class].field_0 == agent_no)
            issue_order_to_group_class(team, group_class, order);
    }
    if (basic_game.mode != 1)
    {
        int none = -1;
        display_order_message(team, none, agent_no, order);
    }
}

extern template class std::vector<rglMeta_mesh *>;

// WBRE_EQUIV _ZN7Mission26agent_update_weapon_meshesEP19rglStrategic_entityPK4ItemPP12rglMeta_mesh: same loop, calls and
// stores (identical holster blocks, same 0x40-byte frame copy, same out-of-line remove/push_back);
// only codegen differs -- GCC keeps the item pointer live in r14 and lays the two sub-blocks out
// with its own branch polarity, so 754 bytes against the target's 664
// Re-holsters the weapons of the entity built by add_troop_or_horse_to_scene: each weapon whose
// kind carries a holster puts its meta mesh on the bone the kind names, unless another weapon of
// the same holster kind already claimed that bone.
void Mission::agent_update_weapon_meshes(rglStrategic_entity *entity, Item const *items,
                                         rglMeta_mesh **meshes)
{
    unsigned char holster_seen[11];
    for (int i = 0; i < 11; i++)
        holster_seen[i] = 0;
    char *id_ptr = (char *)items + 0x1c;
    rglMeta_mesh **slot = meshes + 20;
    do
    {
        int item_id = *(int *)(id_ptr - 4);
        if (item_id >= 0 && (item_kinds[item_id].capabilities & 0x7f0000000ULL) != 0)
        {
            Item_kind &kind = item_kinds[item_id];
            rglMatrix_frame holster;
            int bone;
            int flags;
            kind.get_holster_frame(holster, bone, flags);
            if (!holster_seen[flags] && ((unsigned char)kind.properties != 7 || *(short *)id_ptr != 0))
            {
                holster_seen[flags] = 1;
                rglMeta_mesh *mesh = *slot;
                if (mesh)
                {
                    mesh->visibility_mask = 0xffff;
                }
                else
                {
                    rglMeta_mesh *old = slot[-8];
                    if (old)
                    {
                        rglSkeleton *skel = *(rglSkeleton **)((char *)entity + 0x338);
                        old->visibility_mask = 0xffff;
                        skel->remove_meta_mesh_without_delete(old);
                        old->frame = holster;
                        skel->bones[bone].meta_meshes.push_back(old);
                    }
                    old = slot[-4];
                    if (old)
                    {
                        rglSkeleton *skel = *(rglSkeleton **)((char *)entity + 0x338);
                        old->visibility_mask = 0xffff;
                        skel->remove_meta_mesh_without_delete(old);
                        old->frame = holster;
                        skel->bones[bone].meta_meshes.push_back(old);
                    }
                }
            }
            else if (*slot)
                (*slot)->visibility_mask = 0;
        }
        id_ptr -= 8;
        slot--;
    } while (slot != meshes + 16);
}

// The multiplayer Agent_group overlaying a mission team slot (see
// agent_group.cpp for the layout and listen_all itself); only the entry point
// and the slot stride are needed here.
class Agent_group
{
  public:
    void listen_all(int const &agent_no, bool const &flag);

    int field_0;      // 0x00 group id
    char pad_8[0x18]; // 0x08 vector of classes
};

// WBRE_EQUIV _ZN7Mission22assign_player_to_agentERKiS1_: GCC 5.4 keeps the agent
// chunk pointer in a register while the target re-derives it from cur_mission at
// every use (531 vs 638 bytes); identical stores, clamps, calls and branches
void Mission::assign_player_to_agent(int const &player_no, int const &agent_no)
{
    Network_player &player = multiplayer_data.players[player_no];
    player.agent_no = agent_no;
    *(char *)&player.field_f388 = 1;
    Agent &agent = cur_mission->agents[agent_no];
    agent.player_no = player_no;
    if (player_no == multiplayer_data.local_player_slot)
    {
        agent.controller = 2;
        player_agent_no = agent_no;
        char const *pos = (char const *)&agent.position;
        unsigned long long *dst = (unsigned long long *)field_d7ec;
        dst[1] = *(unsigned long long const *)(pos + 8);
        dst[0] = *(unsigned long long const *)pos;
        cur_game->player_troop = agent.troop_no;
        m_53bd0 = 0;
        m_53bd4 = 0;
        anim_record_start = 0;
        anim_record_count = 0;
        field_4c0 = 1;
        reset_first_third_person_view();
    }
    else
        agent.controller = 0;

    // Re-points the agent at its player's agent-group slot and lets the agent
    // take over the classes it leads (host/server modes only).
    if (basic_game.mode == 0)
    {
        int group_no;
        if (agent.player_no < 0)
            group_no = agent.group_no_client;
        else
        {
            agent.group_no_client = agent.player_no;
            group_no = agent.player_no;
        }
        if ((unsigned)group_no >= 8)
            group_no = 7;
        ((Agent_group *)((char *)this + 0xa6e8 + group_no * 0x20))->listen_all(agent_no, false);
    }
    else if (basic_game.mode != 1)
    {
        if (agent.player_no >= 0)
        {
            agent.group_no_client = agent.player_no;
            int group_no = agent.group_no_client;
            if ((unsigned)group_no >= 0xfb)
                group_no = 0xfa;
            ((Agent_group *)((char *)this + 0xa6e8 + group_no * 0x20))->listen_all(agent_no, false);
        }
    }
    if ((unsigned)(basic_game.mode - 2) <= 1)
    {
        MPL_event event;
        network_manager.get_assign_player_to_agent_event(event, player_no, agent_no);
        ((Server_network *)((char *)&network_manager + 0xf0))->broadcast_event_to_players_on_map(event);
    }
}

// WBRE_EQUIV _ZN7Mission31check_create_multiplayer_agentsEv: same per-player spawn, item-slot sync and reset
// order; only codegen differs (GCC 5.4 keeps the player offset in a register, 815 vs 899 bytes).
void Mission::check_create_multiplayer_agents()
{
    // The mission template the server told this client to load: an unnamed
    // .bss word (the multiplayer client window clears it, the server-info
    // packet sets it), so address the binary's own slot.
    int &cur_map_type_id = *reinterpret_cast<int *>(0x40f30d8);
    struct Lock
    {
        rglCritical_section &cs_;
        Lock(rglCritical_section &c) : cs_(c)
        {
            c.enter(true);
        }
        ~Lock()
        {
            cs_.leave(true);
        }
    } lock(*reinterpret_cast<rglCritical_section *>((char *)&network_manager + 0x60));

    for (int player_no = 0; player_no < 250; player_no++)
    {
        Network_player &player = multiplayer_data.players[player_no];
        if (player.status != 2)
            continue;
        if (!player.field_f381)
            continue;
        if (player.field_f398 != 1)
            continue;
        if ((unsigned int)(player.team - 2) > 1u)
        {
            if (player.field_f390 < 0)
                continue;
            int entry_no = player.field_f39c > 0x7f ? 0x7f : player.field_f39c;
            if (entry_no < 0)
                entry_no = 0;
            vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
            int seed = (vc_rand_seed >> 0x10) & 0x7fff;
            int item_ids[10];
            for (int i = 0; i < 9; i++)
                item_ids[i] = player.item_ids[i];
            item_ids[9] = -1;
            int face = (unsigned int)cur_game->troop_kinds[player.field_f2e8 + 1].flags & 0xf;
            int site_point =
                ((Mission_entry *)mission_templates[cur_map_type_id].entries)[entry_no].site_point;
            int agent_no = add_agent(
                reinterpret_cast<rglMatrix_frame const &>(
                    *(const Site_point_frame *)((const char *)this + 0xb10 + (long long)site_point * 0x138)),
                site_point, player.field_f390, -1, -1, player.team, player_no, seed, face, 0x1ff, 0, 10,
                item_ids, player_no, -1);
            player.agent_no = agent_no;
            if (player.agent_no != -1)
                refresh_site_point(site_point);
            int slot = 8;
            player.field_f381 = 0;
            if (player.item_slot_is_picked_up(slot))
            {
                Agent &agent = cur_mission->agents[player.agent_no];
                cur_mission->agents[agent.horse_agent_no].field_128 = -1;
            }
            Agent &agent = cur_mission->agents[player.agent_no];
            for (int i = 0; i < 8; i++)
                if (agent.item_slot[i].item_id >= 0)
                    agent.item_slot_flag[i] = !player.item_slot_is_picked_up(i);
            player.reset_bought_item_ids();
        }
    }
}

// WBRE_EQUIV _ZN7Mission18add_corpse_to_fadeEP5Agentbb: identical owner_type/shape clear, ground-height
// compare, stacked-entity search and flag tests, corpse-queue push and overflow drain, weapon/quiver mesh
// un-hiding and the reference clear; only codegen differs -- GCC 5.4 inlines rglStable_vector::add_new (the
// target calls it out of line, 1835 vs 1614 bytes), keeps the vector cursor in rbp and devirtualises
// position() against a null vtable test instead of the target's base-implementation compare
// Queues a dead agent for fading out: its body part is dropped, the agent is
// placed on the ground quad it stands on, and either a fade-out slot is taken
// right away (when the body is more than 1.5 m off the ground, or the caller
// forces it) or the agent's input entity is queued behind the other corpses --
// and once more than rgl_config.m_at_0x40 are waiting the oldest ones are
// forced into fade-out slots as well. Finally the held weapon/quiver meshes are
// made visible again and the agent's entity references are cleared.
void Mission::add_corpse_to_fade(Agent *agent, bool stack, bool force_fade)
{
    rglEntity *ent = (rglEntity *)agent->input;
    ent->owner_type = 0;
    float height;
    rglQuad *quad = 0;
    agent->get_ground_height_at(*ent->position(), height, quad);
    if (ent->f_a8)
    {
        delete ent->f_a8;
        ent->f_a8 = 0;
    }
    if (!(fabsf(ent->position()->z - height) > 1.5f) && !force_fade)
    {
        // Standing on solid ground: keep the body until the corpse limit forces
        // it out, riding the entity whose part it lies on when that one moves.
        if (quad && quad->entity_id >= 0)
        {
            rglEntity *found = 0;
            std::vector<rglEntity *> &statics = scene->m_static_entities;
            for (std::vector<rglEntity *>::iterator it = statics.begin(); it < statics.end(); ++it)
                if ((*it)->m_index == quad->entity_id)
                {
                    found = *it;
                    break;
                }
            if (!found)
            {
                std::vector<rglEntity *> &entities = scene->m_entities;
                for (std::vector<rglEntity *>::iterator it = entities.begin(); it < entities.end(); ++it)
                    if ((*it)->m_index == quad->entity_id)
                        found = *it;
            }
            if (found)
            {
                std::vector<rglBody_part *> &parts = found->body_parts;
                if (parts.size() != 0 && (parts[0]->flags & 0x60000))
                {
                    if (stack)
                        ent->initial_frame.o.z = height + 0.2f;
                    if (parts.size() != 0 && (parts[0]->flags & 0x40000))
                        ent->m_move_on = found;
                }
            }
        }
        fade_corpses.push_back((rglStrategic_entity *)agent->input);
        while ((int)fade_corpses.size() > rgl_config.m_at_0x40)
        {
            int id = fading_out_entities.add_new();
            fading_out_entities[id].set_entity(fade_corpses.front(), true);
            fade_corpses.erase(fade_corpses.begin());
        }
    }
    else
    {
        int id = fading_out_entities.add_new();
        fading_out_entities[id].set_entity((rglStrategic_entity *)agent->input, true);
        ent->m_move_on = 0;
    }
    // The agent's entity pointer table (Agent+0x870): the four held weapons and
    // the three quiver groups behind them lose their mesh visibility mask.
    void **entity_ptrs = (void **)((char *)agent + 0x870);
    for (int slot = 0; slot < 4; slot++)
        for (int group = 0; group < 3; group++)
        {
            void *obj = entity_ptrs[9 + group * 4 + slot];
            if (obj)
                *(int *)((char *)obj + 0x108) = 0;
        }
    agent->clear_entity_and_meta_mesh_refs_after_removal();
}

// WBRE_EQUIV _ZN7Mission22check_corpse_movementsEv: identical guards (stacked entity or more than
// rgl_config.m_at_0x40 waiting), the same inlined add_new chunk/free-id bookkeeping, set_entity, erase and
// move_on clear; only codegen differs -- GCC 5.4 inlines the weak vector<int>::emplace_back here (the target
// calls it out of line, 837 vs 925 bytes) and fuses the chunk loop's stores.
void Mission::check_corpse_movements()
{
    std::vector<rglStrategic_entity *> &corpses = fade_corpses;
    std::vector<rglStrategic_entity *>::iterator it = corpses.begin();
    while (it < corpses.end())
    {
        rglStrategic_entity *entity = *it;
        rglEntity *move_on = entity->m_move_on;
        bool stacked = move_on != 0 && move_on->f_171 && !move_on->f_172;
        if (!stacked && (size_t)rgl_config.m_at_0x40 >= corpses.size())
        {
            it++;
            continue;
        }
        int id = fading_out_entities.add_new();
        fading_out_entities[id].set_entity(entity, true);
        corpses.erase(it);
        entity->m_move_on = 0;
        it = corpses.begin();
    }
}

// WBRE_EQUIV _ZN7Mission18refresh_site_pointEi: identical sampling (same box, ground/floor tests,
// visibility check, LCG draws, round flips and tail copies); only codegen differs -- GCC 5.4 folds
// the two flip blocks into one and keeps the sample point in registers (1389 vs 1434 bytes)
// Re-picks the spawn position of one site point: samples points in a small box
// around the stored position, keeps the first one whose ground quad is a floor
// (flagged, or steep enough to count as ground), whose height is within 2 of the
// stored position and from which the stored position is visible, and moves the
// stored position onto it. A round gives up after 101 samples; then the stored
// frame is restored from the backup and the samples are taken in the mirrored
// direction, for at most 10 rounds.
void Mission::refresh_site_point(int site_point)
{
    Site_point_frame &sp = *(Site_point_frame *)((const char *)this + 0xb10 + (long long)site_point * 0x138);
    sp.field_e0 = 0.1f;
    sp.msec = rgl_cur_msec[sp.msec_index];
    int tries = sp.tries;
    sp.quad = 0;
    // The target tests the wrapped successor, so keep the wrap (a saturated
    // `tries` must not be folded into `tries > 9`).
    unsigned int next = (unsigned int)tries + 1u;
    sp.tries = (int)next;
    float spread_x;
    float spread_y;
    float spread_z;
    int rounds = 0;
    int draws = 0;
    if ((int)next > 10)
    {
        memcpy(&sp.frame, &sp.backup, sizeof(rglMatrix_frame));
        int no = sp.flip_no + 1;
        sp.flip_no = no;
        sp.tries = 0;
        float s = (no & 1) ? -0.6f : 0.6f;
        spread_x = s * sp.frame.rot_s.x - 1.8f * sp.frame.rot_f.x;
        spread_y = s * sp.frame.rot_s.y - 1.8f * sp.frame.rot_f.y;
        spread_z = s * sp.frame.rot_s.z - 1.8f * sp.frame.rot_f.z;
    }
    else
    {
        spread_x = 1.2f * sp.frame.rot_s.x;
        spread_y = 1.2f * sp.frame.rot_s.y;
        spread_z = 1.2f * sp.frame.rot_s.z;
    }
    for (;;)
    {
        rglVec3 pos;
        pos.x = spread_x + sp.frame.o.x;
        pos.y = spread_y + sp.frame.o.y;
        pos.z = spread_z + sp.frame.o.z;
        float height;
        rglQuad *quad = 0;
        scene->get_ground_height_at(pos, height, quad);
        if (quad != 0)
        {
            sp.quad = quad;
            if ((quad->flags & 0x10) != 0 || fabsf(quad->vertices[4].z) > 0.35f)
            {
                if (fabsf(sp.frame.o.z - height) < 2.0f)
                {
                    rglVec3 eye = sp.frame.o;
                    eye.z += 0.7f;
                    rglVec3 foot = pos;
                    foot.z = height + 0.7f;
                    if (scene->check_point_can_see_point(eye, foot, 15.0f, 0) != 0)
                    {
                        sp.frame.o = pos;
                        sp.frame.o.z = height;
                        break;
                    }
                }
            }
        }
        unsigned int seed = vc_rand_seed;
        seed = seed * 0x343fd + 0x269ec3;
        vc_rand_seed = seed * 0x343fd + 0x269ec3;
        if (++draws > 100)
        {
            if (++rounds > 9)
                break;
            memcpy(&sp.frame, &sp.backup, sizeof(rglMatrix_frame));
            int no = sp.flip_no + 1;
            sp.flip_no = no;
            sp.tries = 0;
            float s = (no & 1) ? -0.6f : 0.6f;
            spread_x = s * sp.frame.rot_s.x - 1.8f * sp.frame.rot_f.x;
            spread_y = s * sp.frame.rot_s.y - 1.8f * sp.frame.rot_f.y;
            spread_z = s * sp.frame.rot_s.z - 1.8f * sp.frame.rot_f.z;
            draws = 0;
            continue;
        }
        int r1 = (int)((seed >> 0x10) & 0x7fff) % 15817;
        int r2 = (int)((vc_rand_seed >> 0x10) & 0x7fff) % 15817;
        spread_x = ((float)r1 / 15817.0f - 0.5f) * 1.2f;
        spread_y = ((float)r2 / 15817.0f - 0.5f) * 1.2f;
    }
    if (sp.quad == 0)
    {
        void *row = *(void **)((char *)scene + 0x80);
        sp.quad = *(rglQuad **)row;
    }
    if (sp.tries == 0)
        memcpy(&sp.backup, &sp.frame, sizeof(rglMatrix_frame));
}

// The parts of the multiplayer record (include/multiplayer_data.h's layout) the
// blood-stain broadcast reads beyond status and the pending-agent flag.
struct Blood_stain_player_view
{
    char pad_0[0xf310];
    int pending_load; // 0xf310 nonzero while the player is still loading
    char pad_f314[0xf4e8 - 0xf314];
    rglVec3 last_position; // 0xf4e8 last position received from the player
};

// The status field of an agent (private in Agent); the blood paint only tests it.
struct Blood_agent_status
{
    char pad_0[0x34];
    int status; // 0x0034 1 while alive
};

// WBRE_EQUIV _ZN7Mission15add_blood_paintERKiS1_RK7rglVec3S4_RKfS1_: identical guards, offsets, call arguments and branch conditions; the target keeps the blood loop's "first valid id" search as a rotated do-while and jumps straight into the loop from the two camera/player distance tests, while GCC 5.4 materialises the paint decision in a flag and lays the blocks out in source order (0x7ac vs 0x722 bytes)
void Mission::add_blood_paint(int const &agent_no, int const &other_agent_no, rglVec3 const &pos,
                              rglVec3 const &dir, float const &amount, int const &stain_type)
{
    // 0.4 / 0.7 / 1.0 of the requested amount, by the stain type.
    float blood = 0.4f;
    if (stain_type != 2)
    {
        blood = 0.7f;
        if (stain_type != 1)
            blood = 1.0f;
    }

    if (basic_game.mode == 1)
    {
        if (rgl_config.m_at_0x20 <= 1)
        {
            if (rgl_config.m_at_0x20 != 1)
                return;
            int player = player_agent_no;
            if (player < 0 || player >= agents.num_allocated)
                return;
            Agent &player_agent = agents[player];
            if (!player_agent.valid || ((Blood_agent_status *)&player_agent)->status != 1)
                return;
        }
        Agent &agent = agents[agent_no];
        agent.add_blood_to_body_meshes(pos, blood * amount);
        // A mount that is out of range or unpainted still leaves the rider's turn.
        int other = agent.horse_agent_no;
        if (other < 0 || other >= agents.num_allocated || !agents[other].valid || !agents[other].input)
        {
            other = agent.rider_agent_no;
            if (other < 0 || other >= agents.num_allocated || !agents[other].valid || !agents[other].input)
                return;
        }
        agents[other].add_blood_to_body_meshes(pos, blood * amount);
        return;
    }

    bool paint = false;
    if (rgl_config.m_at_0xd4 != 0 && (cur_mission->field_d77c & 1) == 0)
    {
        bool near = false;
        if (rgl_config.m_at_0x20 > 1)
        {
            const rglVec3 &cam = cur_mission->camera_position;
            float dx = pos.x - cam.x;
            float dy = pos.y - cam.y;
            float dz = pos.z - cam.z;
            near = 70.0f > dz * dz + (dy * dy + dx * dx);
        }
        if (!near && rgl_config.m_at_0x20 > 0)
        {
            int player = player_agent_no;
            if (player >= 0 && player < agents.num_allocated)
            {
                Agent &agent = agents[player];
                if (agent.valid)
                {
                    const rglVec3 &target = cur_mission->agents[cur_mission->player_agent_no].position;
                    float dx = pos.x - target.x;
                    float dy = pos.y - target.y;
                    float dz = pos.z - target.z;
                    near = 70.0f > dz * dz + (dy * dy + dx * dx);
                }
            }
        }
        paint = near;
    }

    if (paint)
    {
        float offset_z = pos.z - 1.0f;
        if (agents.num > 0)
        {
            int id = 0;
            while (id < agents.num && !agents[id].valid)
                id++;
            if (id < agents.num)
            {
                for (;;)
                {
                    Agent &agent = agents[id];
                    // The paint reaches further when the agent wields an axe or
                    // polearm, and furthest when it also rides.
                    Item weapon = agent.get_weapon_item(0);
                    float radius = 2.25f;
                    if (weapon.item_id >= 0 && agent.agent_class != 0 &&
                        (item_kinds[weapon.item_id].properties & 0xff) == 4)
                    {
                        radius = 3.0625f;
                        if (agent.horse_agent_no >= 0)
                            radius = 4.84f;
                    }
                    const rglVec3 &agent_pos = agent.position;
                    float dx = agent_pos.x - pos.x;
                    float dy = agent_pos.y - pos.y;
                    float dz = agent_pos.z - offset_z;
                    if (radius > dz * dz + (dy * dy + dx * dx))
                        agent.add_blood_to_body_meshes(pos, blood * amount);
                    agents.next(id);
                    if (id >= agents.num)
                        break;
                }
            }
        }
    }

    if ((unsigned)(basic_game.mode - 2) <= 1)
    {
        // The sweep starts at players[1]: slot 0 is the local player's own record.
        char *base = (char *)&multiplayer_data.players[1];
        char *last = base + 249 * 0x103c8;
        for (; base != last; base += 0x103c8)
        {
            Network_player &record = *(Network_player *)base;
            Blood_stain_player_view &player = *(Blood_stain_player_view *)base;
            if (record.status != 2 || record.field_f398 != 1 || player.pending_load == 0)
                continue;
            float dx = player.last_position.x - pos.x;
            float dy = player.last_position.y - pos.y;
            float dz = player.last_position.z - pos.z;
            if (!(70.0f > dz * dz + (dy * dy + dx * dx)))
                continue;

            int hit = agent_no;
            rglVec3 stain_a;
            stain_a.x = 0.0f;
            stain_a.y = 0.0f;
            stain_a.z = 0.0f;
            int other = other_agent_no;
            rglVec3 stain_b;
            stain_b.x = 0.0f;
            stain_b.y = 0.0f;
            stain_b.z = 0.0f;
            if (hit >= 0 && hit < agents.num_allocated)
            {
                Agent &agent = agents[hit];
                if (agent.valid && agent.input)
                {
                    const rglVec3 &agent_pos = agent.position;
                    dx = agent_pos.x - pos.x;
                    dy = agent_pos.y - pos.y;
                    dz = agent_pos.z - pos.z;
                    if (dz * dz + (dy * dy + dx * dx) < 16.0f)
                    {
                        stain_a.x = pos.x - agent_pos.x;
                        stain_a.y = pos.y - agent_pos.y;
                        stain_a.z = pos.z - agent_pos.z;
                    }
                    else
                        hit = -1;
                }
            }
            if (other >= 0 && other < agents.num_allocated)
            {
                Agent &agent = agents[other];
                if (agent.valid && agent.input)
                {
                    const rglVec3 &agent_pos = agent.position;
                    dx = agent_pos.x - pos.x;
                    dy = agent_pos.y - pos.y;
                    dz = agent_pos.z - pos.z;
                    if (dz * dz + (dy * dy + dx * dx) < 16.0f)
                    {
                        stain_b.x = pos.x - agent_pos.x;
                        stain_b.y = pos.y - agent_pos.y;
                        stain_b.z = pos.z - agent_pos.z;
                    }
                    else
                        other = -1;
                }
            }
            MPL_event event;
            network_manager.get_create_blood_stains_and_particles_event(event, hit, other, stain_a, stain_b,
                                                                        dir, amount, stain_type);
            record.add_event_to_send(event);
        }
    }
}

// Builds the four border wall quads around the mission bounds (each 2*half
// wide, from 50 below ground to 100 above) and adds them to the scene as
// physics bodies, one per side, rotated -90/90/180/0 degrees about up.
// WBRE_EQUIV _ZN7Mission20create_havok_bordersEv: identical structure (same
// quad layout writes, same devirtualised-inlined box_min_/box_max_ scans with
// the shared num_edges>0 assert, same four rotate_about_up calls with the same
// angles, same per-wall o = rot_s*dx + rot_f*dy accumulation order, same
// flags/set_frame/add_body loop); differs only in codegen: the target unrolls
// the identity-frame init while GCC keeps a loop, the box-scan loops swap
// register roles (endianness of min/max registers and the shared vs duplicated
// end pointer), and the wall blocks schedule the mulss/addss chain differently
// (the target keeps every coefficient in a separate register).
void Mission::create_havok_borders()
{
    float span_x = bounds_max_x - bounds_min_x;
    float span_y = bounds_max_y - bounds_min_y;
    float size = span_x < span_y ? span_y : span_x;
    float half = size * 0.5f;
    float neg_half = -half;

    rglBody_part *borders[4];
    for (int i = 0; i < 4; i++)
    {
        rglQuad *quad = new rglQuad;
        quad->vertices[0].x = neg_half;
        quad->vertices[0].y = 0.0f;
        quad->vertices[0].z = -50.0f;
        quad->vertices[1].x = half;
        quad->vertices[1].y = 0.0f;
        quad->vertices[1].z = -50.0f;
        quad->vertices[2].x = half;
        quad->vertices[2].y = 0.0f;
        quad->vertices[2].z = 100.0f;
        quad->vertices[3].x = neg_half;
        quad->vertices[3].y = 0.0f;
        quad->vertices[3].z = 100.0f;
        quad->vertex_count = 4;
        quad->refresh_edge_normals();
        // The target devirtualises and inlines refresh_min_max()'s box_min_()/
        // box_max__() calls here, assert included (a virtual dispatch would
        // skip the assert under the fuzzer's synthetic vtable); the ternaries
        // reproduce the target's fused minss/maxss semantics.
        if (!(quad->vertex_count > 0))
            __assert_fail("num_edges > 0", "/home/taleworlds/Develop/MBExp/Program/src/../../rgl/rglBody.h",
                          733, "virtual rglVec3 rglQuad::box_min_()");
        rglVec3 mn = quad->world_vertices[0];
        for (int i = 1; i < quad->vertex_count; i++)
        {
            const rglVec3 &v = quad->world_vertices[i];
            mn.x = (mn.x < v.x) ? mn.x : v.x;
            mn.y = (mn.y < v.y) ? mn.y : v.y;
            mn.z = (mn.z < v.z) ? mn.z : v.z;
        }
        quad->m_box_min = mn;
        if (!(quad->vertex_count > 0))
            __assert_fail("num_edges > 0", "/home/taleworlds/Develop/MBExp/Program/src/../../rgl/rglBody.h",
                          742, "virtual rglVec3 rglQuad::box_max_()");
        rglVec3 mx = quad->world_vertices[0];
        for (int i = 1; i < quad->vertex_count; i++)
        {
            const rglVec3 &v = quad->world_vertices[i];
            mx.x = (mx.x > v.x) ? mx.x : v.x;
            mx.y = (mx.y > v.y) ? mx.y : v.y;
            mx.z = (mx.z > v.z) ? mx.z : v.z;
        }
        quad->m_box_max = mx;
        borders[i] = quad;
    }

    rglMatrix_frame frames[4];
    for (int i = 0; i < 4; i++)
        frames[i].identity();

    float neg_pi_over_2 = -1.5707964f;
    frames[0].rotate_about_up(neg_pi_over_2);

    float two_half = half + half;
    {
        float dx = -half - bounds_min_x;
        float dy = bounds_min_x + two_half;
        frames[0].o.x = (frames[0].rot_s.x * dx + frames[0].o.x) + frames[0].rot_f.x * dy;
        frames[0].o.y = frames[0].rot_f.y * dy + (frames[0].rot_s.y * dx + frames[0].o.y);
        frames[0].o.z = frames[0].rot_f.z * dy + (frames[0].rot_s.z * dx + frames[0].o.z);
    }

    float pi_over_2 = 1.5707964f;
    frames[1].rotate_about_up(pi_over_2);
    {
        float dx = half + bounds_min_x;
        float dy = -bounds_min_x;
        frames[1].o.x = (frames[1].rot_s.x * dx + frames[1].o.x) + frames[1].rot_f.x * dy;
        frames[1].o.y = frames[1].rot_f.y * dy + (frames[1].rot_s.y * dx + frames[1].o.y);
        frames[1].o.z = frames[1].rot_f.z * dy + (frames[1].rot_s.z * dx + frames[1].o.z);
    }

    float pi = 3.1415927f;
    frames[2].rotate_about_up(pi);
    {
        float dx = -half - bounds_min_x;
        float dy = -bounds_min_x;
        frames[2].o.x = (frames[2].rot_s.x * dx + frames[2].o.x) + frames[2].rot_f.x * dy;
        frames[2].o.y = frames[2].rot_f.y * dy + (frames[2].rot_s.y * dx + frames[2].o.y);
        frames[2].o.z = frames[2].rot_f.z * dy + (frames[2].rot_s.z * dx + frames[2].o.z);
    }
    {
        float dx = half + bounds_min_x;
        float dy = bounds_min_x + two_half;
        frames[3].o.x = (frames[3].rot_s.x * dx + frames[3].o.x) + frames[3].rot_f.x * dy;
        frames[3].o.y = frames[3].rot_f.y * dy + (frames[3].rot_s.y * dx + frames[3].o.y);
        frames[3].o.z = frames[3].rot_f.z * dy + (frames[3].rot_s.z * dx + frames[3].o.z);
    }

    for (int i = 0; i < 4; i++)
    {
        rglBody_part *part = borders[i];
        part->flags = 0x1000c;
        part->set_frame(frames[i]);
        scene->add_body(part, frames[i], false);
    }
}
