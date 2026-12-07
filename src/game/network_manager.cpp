// Network_manager: reconstructed event/serialization methods.
//
// The getters build a scratch Network_buffer, append the serialised event
// payload into it, then fold it into the MPL_event. MPL_event's 16-bit type
// tag lives at offset 0x8 (the leading 8 bytes are opaque) and it carries two
// further int flags at 0x218/0x21c that some setters set. Network_buffer is a
// 0x608-byte small buffer: two ints, 0x5e0 bytes inline, a data pointer, a
// write pointer, two ints and a trailing pointer; its inline ctor/dtor and the
// append_* methods are what the out-of-line getters emit around the calls.

#include <pthread.h>
#include <cmath>
#include <cstring>
#include <ctime>
#include <new>
#include <vector>

#include "../../include/rgl_math.h"
#include "../rgl/rgl_vec.h"

class alignas(8) rglString
{
  public:
    rglString();
    rglString(char const *s);
    rglString(rglString const &s);
    rglString &operator=(rglString const &s);
    ~rglString();
    void append(int const &value);
    void append(char c);
    rglString &operator=(char const *s);
    char const *char_p() const;
    bool begins_with(rglString const &other) const;

  private:
    char data_[0x98];
};

class rglCritical_section
{
  public:
    void enter(bool nested);
    void leave(bool nested);

  private:
    int m_atomic;
    char pad_[4];
    char m_mutex[40]; // pthread_mutex_t
};

class MPL_event;

class Network_buffer;
extern void append_bits_from_uint32_to_buffer(unsigned int *inline_, int &bit_state,
                                              unsigned int const &value, unsigned int const &num_bits);
static __attribute__((noinline, cold)) void network_buffer_grow(Network_buffer &buffer, int const &needed);

class Network_buffer
{
  public:
    void ensure_capacity(int const &needed)
    {
        if (needed > f1_)
            network_buffer_grow(*this, needed);
    }
    Network_buffer()
    {
        ptr_ = inline_;
        f0_ = 0;
        f1_ = 0x2ee0;
        data_ = 0;
        bit_state_ = 0;
        num_bits_ = 0;
        f6_ = 0;
    }
    Network_buffer(int)
    {
        f0_ = 0;
        f1_ = 0x2ee0;
        data_ = 0;
        ptr_ = inline_;
        bit_state_ = 0;
        num_bits_ = 0;
        f6_ = 0;
    }
    Network_buffer(int, int)
    {
        f0_ = 0;
        f1_ = 0x2ee0;
        data_ = 0;
        ptr_ = inline_;
        bit_state_ = 0;
        num_bits_ = 0;
    }
    ~Network_buffer()
    {
        if (data_)
            operator delete(data_);
    }
    void append_int(int const &value, int const &bits, int const &num_bits);
    void append_uint(unsigned int const &value, int const &bits, int const &num_bits);
    void append_uint16(unsigned short const &value, int const &bits, int const &num_bits);
    void append_float(float const &value, int const &bits, float const &scale, float const &offset);
    void append_vec3(rglVec3 const &v, int const &bits, float const &scale, float const &offset);
    void append_string(rglString const &s, int const &bits);
    void append_matrix_frame(rglMatrix_frame const &m, int const &b0, float const &s0, float const &o0,
                             int const &b1, float const &s1, float const &o1);
    void append_uint64(unsigned long long const &value, int const &bits);
    int get_event_size_in_bits(MPL_event const &event) const;

    int f0_;
    int f1_;
    unsigned char inline_[0x5e0];
    void *data_;
    unsigned char *ptr_;
    int num_bits_;
    int bit_state_;
    void *f6_;
};

class MPL_event
{
  public:
    MPL_event();
    void append_buffer(Network_buffer const &buffer);
    long long f0_;       // 0x0
    unsigned short type; // 0x8
    char pad_a[2];       // 0xA
    int int_0c_;         // 0xC
    char pad_10[0x20c - 0x10];
    int size_20c_;      // 0x20c
    int int_210_;       // 0x210
    int int_214_;       // 0x214
    int flag_218_;      // 0x218
    int flag_21c_;      // 0x21c
    double double_220_; // 0x220
};

struct Server_player_agent_data
{
    int f0 = 0xc61c4000;
    int f4 = 0xc61c4000;
    int f8 = 0xc61c4000;
    int f12;
    int f16 = 0;
};

struct Server_data_cell
{
    int f00;
    int f04;
    int f08;
    int f0c;
    int f10;
    int f14;
    char pad_18[4];
    int f1c;
    int f20;
    int f24;
    char pad_28[4];
    int f2c;
};

struct Client_data_cell
{
    int f00;
    int f04;
    int f08;
    int f0c;
    int f10;
    int f14;
    char pad_18[4];
    int f1c;
    int f20;
    int f24;
    char pad_28[4];
    int f2c;
    int f30;
};

class MBNetPeer
{
  public:
    void add_to_send_queue(Network_buffer const &buf);
    char pad_[0xeac8];
    std::vector<Server_player_agent_data> agents_;
    char pad_mid_[0x9e2];
    short s0_;
    short s2_;
    char pad_end_[0xf02];
};

struct Multiplayer_data
{
    void disconnect_player_later_with_notification(int const &player);
    char pad_0[0x54];
    char field_54; // 0x54: a server search / server thread is running
    char pad_55[0x1a8 - 0x55];
    MBNetPeer players[250];
    char pad_1_[0xfdb300 - 0xfdb2f8];
    std::vector<Server_data_cell> server_tables_[2];
    std::vector<Client_data_cell> client_tables_[2];
};
extern Multiplayer_data multiplayer_data;

struct Client_network
{
    void reset_table_data_to_default(int const &a, int const &b);
    void client_produce_outputs_to_multiplayer_all();
    void client_consume_inputs_from_multiplayer(bool const &flag);
};

struct Server_network
{
    Server_network();
    void reset_table_data_to_default(int const &a, int const &b);
    void reset();
    void server_consume_inputs_from_multiplayer();
    void handle_packet_losses();
    void server_produce_outputs_to_multiplayer_all();
};

struct Mission
{
    void multiplayer_callback_write_agent_to_buffer(int agent, Network_buffer &buf);
    void multiplayer_callback_write_missile_to_buffer(int missile, Network_buffer &buf);
    void multiplayer_callback_write_mission_object_to_buffer(int object, Network_buffer &buf,
                                                             bool const &flag);
};
extern Mission *cur_mission;
extern void append_bits_from_uint32_to_buffer(unsigned int *inline_, int &bit_state,
                                              unsigned int const &value, unsigned int const &num_bits);
extern unsigned int vc_rand_seed;
extern char g_net_flag;
extern int num_item_kinds;
extern int num_mob_kinds;
struct Module_ini_options
{
    char pad_0[0x1b8];
    int field_1b8; // 0x1b8
};
extern Module_ini_options module_ini_options;

struct Game_sounds
{
    char pad_[0x10];
    int sound_array_[1];
};
extern Game_sounds game_sounds;
extern char *cur_game;
extern "C" void mbnet_initialize();
extern "C" void *mbnet_host_create(int flag);
extern void *rgl_begin_thread(void *(*fn)(void *arg), unsigned int stack_size, void *arg);
extern void *communicate_as_server_search(void *arg);
void *communicate_as_client(void *arg);
extern unsigned long rgl_cur_msec[5];
extern int get_num_bits_required_for_unsigned_amount(unsigned int value);
extern "C" int mbnet_protocol_receive_incoming_commands(void *host, bool *flag);
extern void mbnet_protocol_send_keep_alives_and_ping(void *host);
// Serialisation bit-width constants (DAT_01434xxx), passed by reference.
extern int g_cf0;
extern int g_cf4;
extern int g_d5c;
extern int g_d64;
extern int g_d60;
extern int g_d10;
extern int g_d14;
extern int g_d08;
extern int g_d0c;
extern int g_d58;
extern int g_d04;
extern int g_d00;
extern float g_cfc;
extern float g_cf8;
extern int g_cc0;
extern float g_cbc;
extern float g_cb8;
extern int g_c2c;
extern float g_c28;
extern float g_c24;
extern int g_c9c;
extern int g_c98;
extern int g_c94;
extern int g_c90;
extern int g_d74;
extern int g_cec;
extern int g_ce8;
extern int g_c64;
extern float g_c60;
extern float g_c5c;
extern int g_c58;
extern float g_c54;
extern float g_c50;
extern int g_c7c;
extern float g_c78;
extern float g_c74;
extern float g_c30;
extern float g_c34;
extern int g_ce0;
extern int g_ce4;
extern int g_cdc;
extern int g_cd8;
extern float g_cd4;
extern float g_cd0;
extern int g_ccc;
extern float g_cc8;
extern float g_cc4;
extern int g_d18;
extern int g_d1c;
extern int g_d20;
extern int g_d24;
extern int g_d28;
extern int g_d2c;
extern int g_d30;
extern int g_d34;
extern int g_d54;

// Setup-animation event serialisation constants (kept file-local so the function
// stands alone for the equivalence checker).
static int const setup_int_bits = 14;
static int const setup_int_num_bits = 0;
static int const setup_bits_0 = 17;
static float const setup_scale_0 = -50.0f;
static float const setup_offset_0 = 0.01f;
static int const setup_bits_1 = 12;
static float const setup_scale_1 = -1.01f;
static float const setup_offset_1 = 0.0005f;
static float const setup_float_offset = 0.0f;
static float const setup_float_scale = 0.01f;
static float const setup_else_offset = -3000.0f;
static float const setup_else_scale = 0.01f;

// Combat-message event serialisation constants (values from the target .rodata).
static int const combat_int_num_bits = -1;
static int const combat_uint_constants[4] = {0, 5, 0, 5};

// Per-team serialization table: five ints per team (sent via get_team_data_event,
// received by the client's network event handler).
extern int team_data[][5];

// Mission-object sound event serialisation bit widths (const in .rodata).
static int const g_mos_bits0 = 0;
static int const g_mos_bits0b = 0;
static int const g_mos_bits12 = 12;
static int const g_mos_bits0c = 0;
static int const g_mos_bits14 = 14;

// Address blob the mbnet layer hands to the address formatter.
struct MBNetAddress
{
    unsigned int address; // 0
    unsigned char pad[0xc];
};

// Minimal HTTP request helper (real definitions live in request.cpp).
class HTTPRequest : public rglString
{
};
class Request
{
  public:
    static int SendHTTP(const rglString &url, const unsigned char *data, int size, HTTPRequest *result,
                        bool https);
};

class Network_player
{
  public:
    void reset();
    void find_packet_size_and_average_dt_to_send_packet();

    int status; // 0x000
    char pad_4[0xf544 - 0x4];
    int field_f544; // 0xf544 packet size in bytes
    char pad_f548[0xf55c - 0xf548];
    int field_f55c; // 0xf55c bytes sent in the last interval
    int field_f560; // 0xf560 bytes per second
    int field_f564; // 0xf564
    int field_f568; // 0xf568
    int field_f56c; // 0xf56c
    char pad_f570[0x103c8 - 0xf570];
};

struct Basic_game_statistics
{
    char pad_0[0x7e30];
    int mode;                   // 0x7e30
    unsigned int bit_masks[33]; // 0x7e34 (1 << n) - 1
};
extern Basic_game_statistics basic_game;

// Inline copies of the Network_buffer bit writer and capacity growth used by the
// combat-message element loop (the target inlines both there).
static inline void network_buffer_append_bits_inline(unsigned int *buffer, int &pos,
                                                     unsigned int const &value, unsigned int const &bits)
{
    unsigned int word = pos >> 5;
    unsigned int shift = pos & 0x1f;
    if (shift == 0)
        buffer[word] = value;
    else
    {
        int n = 32 - shift;
        if (n > (int)bits)
            n = bits;
        buffer[word] = (~(basic_game.bit_masks[(unsigned int)n] << shift) & buffer[word]) | (value << shift);
        if ((unsigned int)n < bits)
        {
            unsigned int mask = basic_game.bit_masks[bits - n];
            unsigned int hi = value & (mask << n);
            hi >>= n;
            buffer[word + 1] = (buffer[word + 1] & ~mask) | hi;
        }
    }
    pos += bits;
}

static inline void network_buffer_append_uint32_inline(Network_buffer &buffer, unsigned int const &value,
                                                       int const &bits, int const &offset)
{
    int needed = buffer.num_bits_ + bits;
    if (needed > buffer.f1_)
    {
        while (needed > buffer.f1_)
            buffer.f1_ += buffer.f1_;
        unsigned char *p = new unsigned char[buffer.f1_ >> 3];
        int bytes = buffer.num_bits_ >> 3;
        if (buffer.num_bits_ & 7)
            bytes++;
        memcpy(p, buffer.ptr_, bytes);
        if (buffer.data_)
            operator delete(buffer.data_);
        buffer.data_ = p;
        buffer.ptr_ = p;
    }
    unsigned int nbits = bits;
    if (offset != 0)
    {
        unsigned int v = value - offset;
        network_buffer_append_bits_inline((unsigned int *)buffer.ptr_, buffer.bit_state_, v, nbits);
    }
    else
        network_buffer_append_bits_inline((unsigned int *)buffer.ptr_, buffer.bit_state_, value, nbits);
    buffer.num_bits_ += bits;
}

enum TIMER_COMMAND
{
    TIMER_RESET,
    TIMER_START,
    TIMER_STOP,
    TIMER_ADVANCE,
    TIMER_GETABSOLUTETIME,
    TIMER_GETAPPTIME,
    TIMER_GETELAPSEDTIME
};
extern double DXUtil_Timer(TIMER_COMMAND command);

class Network_manager
{
  public:
    Network_manager();
    inline ~Network_manager()
    {
        reinterpret_cast<rglString *>(reinterpret_cast<char *>(this) + 0x310)->~rglString();
        if (ptr_2d0_)
            operator delete(ptr_2d0_);
        if (ptr_2b0_)
            operator delete(ptr_2b0_);
        reinterpret_cast<rglString *>(reinterpret_cast<char *>(this) + 0x218)->~rglString();
        reinterpret_cast<rglString *>(reinterpret_cast<char *>(this) + 0x180)->~rglString();
        if (ptr_128_)
            operator delete(ptr_128_);
        if (ptr_110_)
            operator delete(ptr_110_);
        pthread_mutex_destroy(reinterpret_cast<pthread_mutex_t *>(reinterpret_cast<char *>(this) + 0xa0));
        pthread_mutex_destroy(reinterpret_cast<pthread_mutex_t *>(reinterpret_cast<char *>(this) + 0x68));
    }
    void disconnect();
    void update_statistics();
    void stop_network_and_server_search();
    bool network_thread_active();
    bool is_local_ip_address(rglString const &address);
    int get_new_session_id() const;
    void init_num_bits_required();
    void start_server_search(int const &port);
    bool start_client(unsigned long long const &session_id, rglString const &name, int const &port,
                      rglString const &password);
    bool send_unreliable_packet_to_player(int const &player, Network_buffer const &buf);
    rglString mbnet_address_to_string(MBNetAddress const &addr);
    rglString send_http_request(rglString const &url);
    rglString send_https_request(rglString const &url);
    void ensure_server_table_size(unsigned int size);
    void reset_network();
    void ensure_server_player_agent_data_size(int const &player, int const &size);
    void ensure_server_player_table_size(int const &player, int const &table, int const &size);
    void ensure_client_table_size(int const &table, int const &size);

    void get_clear_scene_event(MPL_event &e);
    void get_combat_message_event(MPL_event &e, int const &param2, unsigned int const &param3,
                                  int const *param4, unsigned int const &param5);
    void get_damage_done_event(MPL_event &e);
    void get_server_disconnect_event(MPL_event &e);
    void get_server_kick_event(MPL_event &e);
    void get_drop_item_event(MPL_event &e);
    void get_client_disconnect_event(MPL_event &e);

    void get_connect_event(MPL_event &e, int const &param);
    void get_player_quit_event(MPL_event &e, int const &param);
    void get_add_stun_event(MPL_event &e, float const &param);
    void get_order_hold_position(MPL_event &e, rglVec3 const &param);
    void get_add_blow_knock_back_event(MPL_event &e, rglVec3 const &param);
    void get_create_new_agent_event(MPL_event &e, int const &param);
    void get_create_new_missile_event(MPL_event &e, int const &param);
    void get_create_new_mission_object_event(MPL_event &e, int const &a, int const &b, int const &c,
                                             bool const &d);
    void get_change_rider_agent_id_event(MPL_event &e, int const &a, int const &b);
    void get_change_horse_agent_id_event(MPL_event &e, int const &a, int const &b, int const &c, int const &d,
                                         int const &f);
    void get_assign_player_to_agent_event(MPL_event &e, int const &a, int const &b);
    void get_send_message_team_server_event(MPL_event &e, int const &a, rglString const &s);
    void get_send_message_all_server_event(MPL_event &e, int const &a, rglString const &s);
    void get_send_message_team_event(MPL_event &e, rglString const &s);
    void get_send_message_all_event(MPL_event &e, rglString const &s);
    void get_notify_change_team_event(MPL_event &e, int const &a, int const &b);
    void get_notify_change_troop_event(MPL_event &e, int const &a, int const &b);
    void get_team_data_event(MPL_event &e, int const &team);
    void get_create_new_player_event(MPL_event &e, int const &a, rglString const &b, unsigned int const &c,
                                     int const &d, unsigned long long const *e6, int const &f, int const &g,
                                     unsigned long long const &h);
    void get_request_to_join_granted_event(MPL_event &e, int const &a, int const &b, int const &c,
                                           unsigned int const &d, int const &e5, int const &f, int const &g,
                                           int const &h, rglString const &i, rglString const &j,
                                           unsigned long long const &k, unsigned long long const &l);
    void get_server_settings_event(MPL_event &e, int const &a, int const &b, int const &c);

    void get_change_gold_event(MPL_event &e, unsigned int const &param);
    void get_viewing_presentation_event(MPL_event &e, unsigned int const &param);
    void get_create_blood_stains_and_particles_event(MPL_event &e, int const &a, int const &b,
                                                     rglVec3 const &v1, rglVec3 const &v2, rglVec3 const &v3,
                                                     float const &f, int const &c);
    void get_delete_mission_object_event(MPL_event &e, int const &param);
    void get_missile_make_invisible_event(MPL_event &e, int const &param);
    void get_missile_stick_on_static_event(MPL_event &e, int const &param, rglMatrix_frame const &m);
    void get_missile_stick_on_agent_event(MPL_event &e, int const &a, int const &b, int const &c,
                                          rglMatrix_frame const &m);
    void get_missile_stick_on_shield_event(MPL_event &e, int const &a, int const &b,
                                           rglMatrix_frame const &m);
    void get_missile_stick_on_mission_object_event(MPL_event &e, int const &a, int const &b,
                                                   rglMatrix_frame const &m);
    void get_item_use_approve_event(MPL_event &e, int const &param);
    void get_stop_animation_event(MPL_event &e, int const &param);
    void get_pick_up_item_event(MPL_event &e, int const &param);
    void get_shoot_missile_event(MPL_event &e, int const &param);
    void get_delete_agent_event(MPL_event &e, int const &param);
    void get_agent_dead_event(MPL_event &e, int const &a, int const &b, int const &c,
                              unsigned int const &death_type, rglVec3 const &v1, int const &d, int e2,
                              rglVec3 const &v2, int const &f, int const &g, int const &h, int const &i);
    void get_horse_retreat_event(MPL_event &e, int const &param);
    void get_set_horse_speed_event(MPL_event &e, rglVec2 const &param);
    void get_add_kick_event(MPL_event &e, int const &param);
    void get_request_server_info_event(MPL_event &e, int const &param);
    void get_request_scene_event(MPL_event &e, int const &a, int const &b);
    void get_send_scene_event(MPL_event &e, int const &a, unsigned char const *b, int const &c);
    void get_request_to_join_denied_event(MPL_event &e, int const &param);
    void get_add_jump_event(MPL_event &e, int const &param);
    void get_module_server_int(MPL_event &e, unsigned int const &a, int const &b);
    void get_module_client_int(MPL_event &e, unsigned int const &a, int const &b);
    void get_module_client_message(MPL_event &e, unsigned int const &param);
    void get_module_client_2_int(MPL_event &e, unsigned int const &a, int const &b, int const &c);
    void get_module_client_3_int(MPL_event &e, unsigned int const &a, int const &b, int const &c,
                                 int const &d);
    void get_module_client_4_int(MPL_event &e, unsigned int const &a, int const &b, int const &c,
                                 int const &d, int const &f);
    void get_particle_system_burst_event(MPL_event &e, int const &a, rglMatrix_frame const &m,
                                         float const &s);
    void get_change_graphics_options_event(MPL_event &e, unsigned int const &a, unsigned int const &b);
    void ensure_server_table_size(int const &a, int const &b);
    void get_module_server_2_int(MPL_event &e, unsigned int const &a, int const &b, int const &c);
    void get_module_server_3_int(MPL_event &e, unsigned int const &a, int const &b, int const &c,
                                 int const &d);
    void get_module_server_4_int(MPL_event &e, unsigned int const &a, int const &b, int const &c,
                                 int const &d, int const &f);
    void get_player_data_event(MPL_event &e, int const &player);
    void get_module_server_message(MPL_event &e, unsigned int const &param);
    void get_module_server_string(MPL_event &e, unsigned int const &a, rglString const &s);
    void get_module_client_string(MPL_event &e, unsigned int const &a, rglString const &s);
    void get_start_stop_using_item_event(MPL_event &e, int const &a, int const &b);
    void get_change_class_leader_event(MPL_event &e, int const &a, int const &b);
    void get_add_fall_event(MPL_event &e, int const &a, unsigned int const &b);
    void get_prop_instance_set_position_event(MPL_event &e, int const &a, rglMatrix_frame const &m);
    void get_make_sound_event(MPL_event &e, int const &a, int const &b, rglVec3 const &v, float const &f,
                              int const &g);
    void get_make_voice_event(MPL_event &e, int const &a, int const &b, int const &c, rglVec3 const &v,
                              float const &f, int const &g);
    void get_make_module_sound_event(MPL_event &e, int const &a, int const &b, int const &c, rglVec3 const &v,
                                     float const &f, int const &g);
    void get_make_mission_object_sound_event(MPL_event &e, int const &a, int const &b, int const &c);
    void get_mob_hit_point_change_event(MPL_event &e, int const &a, int const &b, rglMatrix_frame const &m,
                                        int const &c, int const &d);
    void get_change_agent_modifier_event(MPL_event &e, int a, int b, float c);
    void get_setup_animation_event(MPL_event &e, int const &a, rglMatrix_frame const &m, float const &f,
                                   int const &g, float const &h);
    void get_setup_continuous_animation_event(MPL_event &e, int const &a, rglMatrix_frame const &m,
                                              rglMatrix_frame const &n, float const &f, int const &g,
                                              float const &h);

  private:
    int field_0;                 // 0x00
    int field_4;                 // 0x04
    int field_8;                 // 0x08
    int field_c;                 // 0x0c
    int field_10;                // 0x10
    int field_14;                // 0x14
    int field_18;                // 0x18
    int field_1c;                // 0x1c
    int field_20;                // 0x20
    int field_24;                // 0x24
    int field_28;                // 0x28
    int field_2c;                // 0x2c
    int field_30;                // 0x30
    int field_34;                // 0x34
    int nb_0xfb_;                // 0x38
    int nb_5_;                   // 0x3c
    int nb_a_;                   // 0x40
    int nb_b_;                   // 0x44
    int nb_c_;                   // 0x48
    int nb_d_;                   // 0x4c
    int nb_e_;                   // 0x50
    int nb_f_;                   // 0x54
    bool mbnet_started;          // 0x58
    bool connected;              // 0x59
    char pad_5a[6];              // 0x5a
    rglCritical_section crit_;   // 0x60, 48 bytes
    char pad_90[16];             // 0x90
    char mutex_a0_[40];          // 0xa0 pthread_mutex_t
    char pad_c8[8];              // 0xc8
    void *host_;                 // 0xd0
    int field_d8;                // 0xd8
    int field_dc;                // 0xdc
    int field_e0;                // 0xe0
    char pad_e4[4];              // 0xe4
    void *thread_;               // 0xe8
    int field_f0;                // 0xf0
    char pad_f4[0x1c];           // 0xf4
    void *ptr_110_;              // 0x110
    char pad_118[16];            // 0x118
    void *ptr_128_;              // 0x128
    char pad_130[0x170 - 0x130]; // 0x130
    double field_170;            // 0x170
    bool field_178;              // 0x178
    char pad_179[0x180 - 0x179]; // 0x179
    char pad_180[0x98];          // 0x180 rglString
    char pad_218[0x98];          // 0x218 rglString
    void *ptr_2b0_;              // 0x2b0
    void *field_2b8;             // 0x2b8
    void *field_2c0;             // 0x2c0
    char pad_2c8[8];             // 0x2c8
    void *ptr_2d0_;              // 0x2d0
    void *field_2d8;             // 0x2d8
    void *field_2e0;             // 0x2e0
    bool field_2e8;              // 0x2e8
    char pad_2e9[0x2f0 - 0x2e9]; // 0x2e9
    double field_2f0;            // 0x2f0 last statistics timestamp
    int field_2f8;               // 0x2f8
    int field_2fc;               // 0x2fc
    int field_300;               // 0x300
    int field_304;               // 0x304
    int field_308;               // 0x308
    char pad_30c[0x3a8 - 0x30c]; // 0x30c to end
};
extern Network_manager network_manager;

extern "C" int SDL_AtomicSet(int *atomic, int value);

extern "C" void mbnet_host_destroy(void *host);
extern "C" void *SteamGameServer();
extern "C" void SteamGameServer_Shutdown();
extern "C" void *SteamUser();
extern unsigned long rgl_delta_msec;
extern float rgl_dt[5];

// Steam interface used at shutdown: vfunc 4 takes (uint32, uint16).
class ISteamUserShutdown
{
  public:
    virtual void f0() = 0;
    virtual void f1() = 0;
    virtual void f2() = 0;
    virtual void f3() = 0;
    virtual void f4(unsigned int a, unsigned short b) = 0;
};

// WBRE_EQUIV _ZN15Network_manager13reset_networkEv: identical disconnect/pump/destroy sequences, timer
// arithmetic and Steam shutdown; only register allocation, frame layout and loop rotation differ.
void Network_manager::reset_network()
{
    crit_.enter(true);
    char *mp = reinterpret_cast<char *>(&multiplayer_data);
    bool should_pump = false;
    if (basic_game.mode == 1 && multiplayer_data.field_54 == 0)
    {
        if (*reinterpret_cast<int *>(mp + 0x158) != 0)
        {
            int i = 0;
            multiplayer_data.disconnect_player_later_with_notification(i);
            should_pump = true;
        }
    }
    else
    {
        int i = 1;
        do
        {
            Network_player &player = *reinterpret_cast<Network_player *>(mp + 0x158 + i * 0x103c8);
            if (player.status != 0)
            {
                multiplayer_data.disconnect_player_later_with_notification(i);
                should_pump = true;
            }
            i++;
        } while (i <= 249);
    }
    if (should_pump)
    {
        double start = DXUtil_Timer(TIMER_GETAPPTIME);
        double prev = start;
        do
        {
            bool flag = false;
            int count = 0;
            void *host = network_manager.host_;
            for (;;)
            {
                int received = mbnet_protocol_receive_incoming_commands(host, &flag);
                if (received <= 0)
                    break;
                if (count > 999)
                    break;
                count++;
            }
            if (basic_game.mode == 1)
            {
                Client_network *client =
                    reinterpret_cast<Client_network *>(reinterpret_cast<char *>(&network_manager) + 0x170);
                flag = false;
                client->client_consume_inputs_from_multiplayer(flag);
                client->client_produce_outputs_to_multiplayer_all();
            }
            else
            {
                Server_network *server =
                    reinterpret_cast<Server_network *>(reinterpret_cast<char *>(&network_manager) + 0xf0);
                server->server_consume_inputs_from_multiplayer();
                server->handle_packet_losses();
                server->server_produce_outputs_to_multiplayer_all();
            }
            struct timespec ts;
            ts.tv_sec = 0;
            ts.tv_nsec = 0x2625a00;
            nanosleep(&ts, nullptr);
            double now = DXUtil_Timer(TIMER_GETAPPTIME);
            float dt = (float)(now - prev);
            rgl_dt[0] = dt;
            long long ms = (long long)(100000.0f * dt);
            rgl_cur_msec[0] += ms;
            rgl_delta_msec = ms;
            double now2 = DXUtil_Timer(TIMER_GETAPPTIME);
            if (start + 1.5 <= now2)
                break;
            prev = now;
        } while (true);
    }
    mbnet_host_destroy(host_);
    Network_player *player = reinterpret_cast<Network_player *>(mp + 0x158);
    Network_player *end = reinterpret_cast<Network_player *>(mp + 0x158) + 250;
    for (; player != end; ++player)
        player->reset();
    field_2e8 = 0;
    field_178 = 0;
    field_170 = -1.0;
    *reinterpret_cast<int *>(mp + 0xf4) = 0;
    *reinterpret_cast<int *>(mp + 0xf8) = 0;
    *reinterpret_cast<int *>(mp + 0xf0) = -1;
    reinterpret_cast<Server_network *>(reinterpret_cast<char *>(this) + 0xf0)->reset();
    host_ = 0;
    field_dc = 0;
    field_e0 = 0;
    if (SteamGameServer())
        SteamGameServer_Shutdown();
    if (SteamUser() && *reinterpret_cast<char *>(mp + 0xfdbf60))
    {
        ISteamUserShutdown *user = reinterpret_cast<ISteamUserShutdown *>(SteamUser());
        user->f4(__builtin_bswap32(*reinterpret_cast<unsigned int *>(mp + 0xfdbf64)),
                 *reinterpret_cast<unsigned short *>(mp + 0xfdbf68));
        *reinterpret_cast<char *>(mp + 0xfdbf60) = 0;
    }
    crit_.leave(true);
}

int Network_manager::get_new_session_id() const
{
    vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
    int v = (vc_rand_seed >> 16) & 0x7fff;
    return v % 4000 + 1;
}

void Network_manager::disconnect()
{
    connected = false;
}

void Network_manager::stop_network_and_server_search()
{
    connected = 0;
    g_net_flag = 0;
}

void Network_manager::start_server_search(int const &port)
{
    if (!mbnet_started)
    {
        mbnet_initialize();
        mbnet_started = true;
    }
    host_ = mbnet_host_create(0);
    if (host_ != 0)
    {
        connected = true;
        void *arg = reinterpret_cast<void *>(static_cast<long long>(port));
        multiplayer_data.field_54 = 1;
        thread_ = rgl_begin_thread(communicate_as_server_search, 0x40000, arg);
    }
}

// WBRE_EQUIV _ZN15Network_manager12start_clientERKyRK9rglStringRKiS4_: identical host/player/table reset, client-state
// initialisation, argument packing and thread start; GCC keeps the extra locals in registers and schedules
// the first global store after the connected flag, so only register/frame allocation differs.
bool Network_manager::start_client(unsigned long long const &session_id, rglString const &name,
                                   int const &port, rglString const &password)
{
    network_manager.field_178 = false;
    connected = true;
    host_ = mbnet_host_create(0);
    if (host_ == 0)
        return false;

    char *mp = reinterpret_cast<char *>(&multiplayer_data);
    *reinterpret_cast<int *>(mp + 0xfdb2b4) = 0;
    Network_player *players = reinterpret_cast<Network_player *>(mp + 0x158);
    for (int i = 0; i < 250; i++)
        players[i].reset();

    *reinterpret_cast<int *>(mp + 0xf4) = 0;
    *reinterpret_cast<int *>(mp + 0xf8) = 0;
    for (int i = 0; i < 4; i++)
    {
        int *p = reinterpret_cast<int *>(mp + 0x104) + i * 5;
        p[0] = 0;
        p[1] = 0;
        p[2] = 0;
        p[3] = 0;
        p[4] = -1;
    }
    for (int i = 0; i < 2; i++)
    {
        multiplayer_data.server_tables_[i].clear();
        multiplayer_data.client_tables_[i].clear();
    }
    *reinterpret_cast<int *>(mp + 0x50) = 0;

    *reinterpret_cast<int *>(mp + 0xfdb5c0) = 0xffdc;
    *reinterpret_cast<int *>(mp + 0xfdb5d8) = 0;
    *reinterpret_cast<float *>(mp + 0xfdb2d4) = -1.0f;
    *reinterpret_cast<float *>(mp + 0xfdb2d8) = -1.0f;
    *reinterpret_cast<unsigned long *>(mp + 0xfdb648) = *reinterpret_cast<unsigned long *>(mp + 0xfdb640);
    *reinterpret_cast<char *>(mp + 0xfdb758) = 0;
    *reinterpret_cast<unsigned long *>(mp + 0xfdb6b8) = 0;
    *reinterpret_cast<int *>(mp + 0xfdb6b4) = -1;
    *reinterpret_cast<int *>(mp + 0xfdb6b0) = -1;
    *reinterpret_cast<unsigned long *>(mp + 0xfdb660) = *reinterpret_cast<unsigned long *>(mp + 0xfdb658);
    *reinterpret_cast<unsigned long *>(mp + 0xfdb678) = *reinterpret_cast<unsigned long *>(mp + 0xfdb670);
    *reinterpret_cast<unsigned long *>(mp + 0xfdb698) = *reinterpret_cast<unsigned long *>(mp + 0xfdb688);
    *reinterpret_cast<int *>(mp + 0xfdb6a0) = *reinterpret_cast<int *>(mp + 0xfdb690);
    *reinterpret_cast<unsigned long *>(mp + 0xfdb2e8) = rgl_cur_msec[*reinterpret_cast<int *>(mp + 0xfdb2e0)];
    *reinterpret_cast<unsigned long *>(mp + 0xfdb2f8) = rgl_cur_msec[*reinterpret_cast<int *>(mp + 0xfdb2f0)];

    rglString *password_copy = new rglString(password);
    rglString *name_copy = new rglString(name);
    char *arg = new char[0x20];
    *reinterpret_cast<void **>(arg) = name_copy;
    int *port_copy = new int[1];
    *port_copy = port;
    *reinterpret_cast<void **>(arg + 0x10) = password_copy;
    *reinterpret_cast<void **>(arg + 8) = port_copy;
    unsigned long long *session_copy = new unsigned long long[1];
    *reinterpret_cast<void **>(arg + 0x18) = session_copy;
    *session_copy = session_id;
    thread_ = rgl_begin_thread(communicate_as_client, 0x40000, arg);
    return true;
}

bool Network_manager::network_thread_active()
{
    return thread_ != 0;
}

// WBRE_EQUIV _ZN15Network_manager17update_statisticsEv: identical fields, loop bounds, arithmetic and
// calls (incl. unsigned f560 conversion in the 0.8 clamp); register allocation, frame layout and the
// rotated per-player loop differ (target keeps the player pointer in rbx/r13 and the total in r14).
void Network_manager::update_statistics()
{
    double now = DXUtil_Timer(TIMER_GETAPPTIME);
    if (now - field_2f0 > 1.0)
    {
        if (basic_game.mode != 1)
        {
            int total = 0;
            Network_player *end = (Network_player *)0x40f30c8;
            for (Network_player *p = (Network_player *)0x3128340; p != end; ++p)
            {
                if (p->status == 2)
                {
                    int old_f564 = p->field_f564;
                    p->field_f564 = 0;
                    int old_f56c = p->field_f56c;
                    p->field_f56c = 0;
                    int old_f568 = p->field_f568;
                    p->field_f568 = old_f564;
                    float ratio = (float)old_f56c / (float)old_f568;
                    p->field_f560 = (int)((double)(float)(unsigned int)p->field_f55c / (now - field_2f0));
                    if (ratio <= 0.3f)
                    {
                        if ((float)p->field_f544 * 0.8f < (float)(unsigned int)p->field_f560)
                            p->field_f544 += 1000;
                    }
                    else
                    {
                        int size = (int)((float)p->field_f544 * 0.9f);
                        if (size < 3000)
                            size = 3000;
                        p->field_f544 = size;
                    }
                    p->find_packet_size_and_average_dt_to_send_packet();
                    total += p->field_f544;
                    p->field_f55c = 0;
                }
            }
            if (total > field_f0)
            {
                float scale = (float)field_f0 / (float)total;
                for (Network_player *p = (Network_player *)0x3128340; p != end; ++p)
                {
                    if (p->status == 2)
                    {
                        int size = (int)((float)p->field_f544 * scale);
                        if (size < 3000)
                            size = 3000;
                        p->field_f544 = size;
                        p->find_packet_size_and_average_dt_to_send_packet();
                    }
                }
            }
        }
        crit_.enter(true);
        int value_300 = field_300;
        field_300 = 0;
        field_308 = value_300;
        crit_.leave(true);
        int value_2fc = field_2fc;
        field_2fc = 0;
        field_2f0 = now;
        field_304 = value_2fc;
    }
}

void Network_manager::init_num_bits_required()
{
    nb_0xfb_ = get_num_bits_required_for_unsigned_amount(0xfb);
    nb_5_ = get_num_bits_required_for_unsigned_amount(5);
    nb_a_ = get_num_bits_required_for_unsigned_amount(*(unsigned int *)(cur_game + 0x14200));
    nb_b_ = get_num_bits_required_for_unsigned_amount(*(unsigned int *)(cur_game + 0x141b0) + 1);
    nb_c_ = get_num_bits_required_for_unsigned_amount((unsigned int)num_item_kinds + 1);
    nb_d_ = get_num_bits_required_for_unsigned_amount((unsigned int)num_mob_kinds);
    nb_e_ = get_num_bits_required_for_unsigned_amount(*(unsigned int *)&game_sounds);
    nb_f_ = get_num_bits_required_for_unsigned_amount(0x1e);
}

// WBRE_EQUIV _ZN15Network_manager24ensure_client_table_sizeERKiS1_: vector-size loop rotation/inlining,
// register allocation and old-size reload differ; resized range and per-cell reset are the same.
void Network_manager::ensure_client_table_size(int const &table, int const &size)
{
    std::vector<Client_data_cell> &table_data = multiplayer_data.client_tables_[table];
    size_t old_size = table_data.size();
    if (old_size < size)
    {
        do
        {
            table_data.resize(size);
            for (int i = old_size; i < size; ++i)
            {
                Client_data_cell &cell = table_data[i];
                cell.f00 = 0;
                cell.f04 = 0;
                cell.f08 = 0;
                cell.f0c = 0;
                cell.f10 = 0;
                cell.f14 = 0;
                cell.f1c = 0;
                cell.f20 = 0;
                cell.f24 = 0;
                cell.f2c = 0;
                cell.f30 = 0;
                reinterpret_cast<Client_network *>(reinterpret_cast<char *>(&network_manager) + 0x170)
                    ->reset_table_data_to_default(table, i);
            }
        } while (table_data.size() < size);
    }
}

struct Player_agent_data_slot
{
    char pad_0[0xf470];
    std::vector<Server_player_agent_data> agents; // 0xf470
    char pad_f488[0x103c8 - 0xf488];
};

// WBRE_EQUIV _ZN15Network_manager36ensure_server_player_agent_data_sizeERKiS1_: identical loop, stores and
// callee call; only register allocation differs (slot-base vs vector-pointer live in rbp/rbx vs mirrored,
// size/magic constants in r12/r13 vs rbp/r12) and the symbol base is folded into a reloc add vs a lea.
void Network_manager::ensure_server_player_agent_data_size(int const &player, int const &size)
{
    Player_agent_data_slot &slot = reinterpret_cast<Player_agent_data_slot *>(&multiplayer_data)[player];
    std::vector<Server_player_agent_data> &agents = slot.agents;
    while (agents.size() < (size_t)size)
    {
        Server_player_agent_data data;
        agents.push_back(std::move(data));
    }
}

struct Server_player_data_cell
{
    int f0;
    int f4;
    char f8;
    rglString string; // 0x10
    long long f_a8;
    int f_b0;
    long long f_b8;
    int f_c0;

    Server_player_data_cell() : f0(0), f4(0), f8(0), f_a8(0), f_b0(0), f_b8(0), f_c0(0) {}

    float get_priority_multiplier(unsigned int target);
};

// The server's outgoing packet-sequence counter (0x40f33e0, the first field of the
// movement-data block Client_network reads); addressed in place, never copied.
static int &server_packet_seq = *(int *)0x40f33e0;

// WBRE_EQUIV _ZN23Server_player_data_cell23get_priority_multiplierEj: identical control flow and
// values (room = packet_seq - 3 - seq clamped to [1,99], diff = seq - target clamped to max 200,
// result diff*mult*mult; else d = target - seq, d^4 when d <= 29 else 810000.0f). Only codegen
// differs: the target lays the target > seq block out as the fall-through and jumps (jae) to the
// seq >= target block while pre-loading the 810000.0f constant, and normalises the diff clamp to
// cmp 0xc7/cmovg; our GCC inverts the branch (jb), loads packet_seq earlier and normalises the
// clamp to cmp 0xc8/cmovg (branch polarity, instruction scheduling and cmov form only).
float Server_player_data_cell::get_priority_multiplier(unsigned int target)
{
    unsigned int seq = f0;
    if (seq >= target)
    {
        int room = server_packet_seq - 3 - (int)seq;
        int mult = 1;
        if (room > 0)
            mult = room <= 99 ? room : 99;
        int diff = (int)(seq - target);
        if (diff > 200)
            diff = 200;
        return (float)(diff * mult * mult);
    }
    int d = (int)(target - seq);
    if (d <= 29)
    {
        int squared = d * d;
        return (float)(squared * squared);
    }
    return 810000.0f;
}

struct Player_server_table_slot
{
    char pad_0[0xf488];
    std::vector<Server_player_data_cell> tables[2]; // 0xf488, 0xf4a0
    char pad_f4b8[0x103c8 - 0xf4b8];
};

// WBRE_EQUIV _ZN15Network_manager31ensure_server_player_table_sizeERKiS1_S1_: identical loop, vector
// address arithmetic, cell layout/default values and push_back; remaining diff is scheduler choosing
// direct zero stores for the destination cell vs copying the zero fields from the temporary.
void Network_manager::ensure_server_player_table_size(int const &player, int const &table, int const &size)
{
    Player_server_table_slot &slot = reinterpret_cast<Player_server_table_slot *>(&multiplayer_data)[player];
    while (slot.tables[table].size() < (size_t)size)
        slot.tables[table].push_back(Server_player_data_cell());
}

// WBRE_EQUIV _ZN15Network_manager24ensure_server_table_sizeERKiS1_: identical structure, calls and cell
// resets; only the scheduler swapped the two independent movs after _M_default_append (loop-init store vs
// eax copy order), which shifts the remaining bytes.
void Network_manager::ensure_server_table_size(int const &a, int const &b)
{
    std::vector<Server_data_cell> &table_data = multiplayer_data.server_tables_[a];
    size_t old_size = table_data.size();
    if (old_size < (size_t)b)
    {
        table_data.resize(b);
        for (int i = (int)old_size; i < b; ++i)
        {
            Server_data_cell &cell = multiplayer_data.server_tables_[a][i];
            cell.f00 = 0;
            cell.f04 = 0;
            cell.f08 = 0;
            cell.f0c = 0;
            cell.f10 = 0;
            cell.f14 = 0;
            cell.f1c = 0;
            cell.f20 = 0;
            cell.f24 = 0;
            cell.f2c = 0;
            reinterpret_cast<Server_network *>(reinterpret_cast<char *>(&network_manager) + 0xf0)
                ->reset_table_data_to_default(a, i);
        }
    }
}

bool Network_manager::send_unreliable_packet_to_player(int const &player, Network_buffer const &buf)
{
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
    } lock(crit_);
    multiplayer_data.players[player].add_to_send_queue(buf);
    return true;
}

void Network_manager::get_clear_scene_event(MPL_event &e)
{
    e.type = 0x29;
}

// WBRE_EQUIV _ZN15Network_manager24get_combat_message_eventER9MPL_eventRKiRKjPS2_S5_: identical constant
// widths and per-element 32-bit inlined bit appends; register/frame allocation and the inlined
// capacity-growth block's scheduling differ from the target.
void Network_manager::get_combat_message_event(MPL_event &e, int const &param2, unsigned int const &param3,
                                               int const *param4, unsigned int const &param5)
{
    e.type = 0x28;
    Network_buffer buffer;
    e.flag_218_ = 1;
    buffer.append_int(param2, nb_0xfb_, combat_int_num_bits);
    buffer.append_uint(param3, combat_uint_constants[3], combat_uint_constants[2]);
    buffer.append_uint(param5, combat_uint_constants[1], combat_uint_constants[0]);
    for (unsigned int i = 0; i < param5; ++i)
        network_buffer_append_uint32_inline(buffer, (unsigned int)param4[i], 32, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_damage_done_event(MPL_event &e)
{
    e.type = 0x31;
}

void Network_manager::get_server_disconnect_event(MPL_event &e)
{
    e.type = 0x37;
}

void Network_manager::get_server_kick_event(MPL_event &e)
{
    e.type = 0x3d;
}

void Network_manager::get_drop_item_event(MPL_event &e)
{
    e.type = 0x03;
}

void Network_manager::get_client_disconnect_event(MPL_event &e)
{
    e.type = 0x13;
}

void Network_manager::get_connect_event(MPL_event &e, int const &param)
{
    e.type = 0x36;
    Network_buffer buffer;
    buffer.append_int(param, nb_0xfb_, g_d5c);
    e.append_buffer(buffer);
}

void Network_manager::get_player_quit_event(MPL_event &e, int const &param)
{
    e.type = 0x10;
    Network_buffer buffer;
    buffer.append_int(param, nb_0xfb_, g_d5c);
    e.append_buffer(buffer);
}

void Network_manager::get_add_stun_event(MPL_event &e, float const &param)
{
    e.type = 0x3b;
    Network_buffer buffer;
    buffer.append_float(param, g_c2c, g_c28, g_c24);
    e.append_buffer(buffer);
}

void Network_manager::get_order_hold_position(MPL_event &e, rglVec3 const &param)
{
    e.type = 0xe;
    Network_buffer buffer;
    buffer.append_vec3(param, g_d00, g_cfc, g_cf8);
    e.append_buffer(buffer);
}

void Network_manager::get_add_blow_knock_back_event(MPL_event &e, rglVec3 const &param)
{
    e.flag_21c_ = 1;
    e.type = 0x16;
    Network_buffer buffer;
    buffer.append_vec3(param, g_cc0, g_cbc, g_cb8);
    e.append_buffer(buffer);
}

void Network_manager::get_create_new_agent_event(MPL_event &e, int const &param)
{
    e.type = 0x05;
    Network_buffer buffer;
    buffer.append_int(param, g_d64, g_d60);
    cur_mission->multiplayer_callback_write_agent_to_buffer(param, buffer);
    e.append_buffer(buffer);
}

void Network_manager::get_create_new_missile_event(MPL_event &e, int const &param)
{
    e.type = 0x06;
    Network_buffer buffer(0);
    buffer.append_int(param, g_c9c, g_c98);
    cur_mission->multiplayer_callback_write_missile_to_buffer(param, buffer);
    e.append_buffer(buffer);
}

void Network_manager::get_create_new_mission_object_event(MPL_event &e, int const &a, int const &b,
                                                          int const &c, bool const &d)
{
    e.type = 7;
    Network_buffer buffer(0);
    buffer.append_int(a, g_cec, g_ce8);
    buffer.append_int(c, g_d64, g_d60);
    if (b < 0)
    {
        buffer.append_uint(0, 1, 0);
    }
    else
    {
        buffer.append_uint(1, 1, 0);
        buffer.append_uint((unsigned int)b, g_cec, g_ce8);
    }
    cur_mission->multiplayer_callback_write_mission_object_to_buffer(a, buffer, d);
    e.append_buffer(buffer);
}

void Network_manager::get_change_rider_agent_id_event(MPL_event &e, int const &a, int const &b)
{
    e.type = 0x1e;
    Network_buffer buffer;
    buffer.append_int(a, g_d64, g_d60);
    buffer.append_int(b, g_d64, g_d60);
    e.append_buffer(buffer);
}

void Network_manager::get_change_horse_agent_id_event(MPL_event &e, int const &a, int const &b, int const &c,
                                                      int const &d, int const &f)
{
    e.type = 0x1d;
    Network_buffer buffer;
    buffer.append_int(a, g_d64, g_d60);
    buffer.append_int(b, g_d64, g_d60);
    buffer.append_int(c, g_cf0, g_cf4);
    buffer.append_int(d, g_cf0, g_cf4);
    buffer.append_int(f, g_cf0, g_cf4);
    e.append_buffer(buffer);
}

void Network_manager::get_assign_player_to_agent_event(MPL_event &e, int const &a, int const &b)
{
    e.type = 0x32;
    Network_buffer buffer;
    buffer.append_int(a, nb_0xfb_, g_d5c);
    buffer.append_int(b, g_d64, g_d60);
    e.append_buffer(buffer);
}

void Network_manager::get_send_message_team_server_event(MPL_event &e, int const &a, rglString const &s)
{
    e.flag_218_ = 1;
    e.type = 0x20;
    Network_buffer buffer;
    buffer.append_int(a, nb_0xfb_, g_d5c);
    buffer.append_string(s, g_d74);
    e.append_buffer(buffer);
}

void Network_manager::get_send_message_all_server_event(MPL_event &e, int const &a, rglString const &s)
{
    e.flag_218_ = 1;
    e.type = 0x21;
    Network_buffer buffer;
    buffer.append_int(a, nb_0xfb_, g_d5c);
    buffer.append_string(s, g_d74);
    e.append_buffer(buffer);
}

void Network_manager::get_send_message_team_event(MPL_event &e, rglString const &s)
{
    e.type = 0xc;
    Network_buffer buffer;
    buffer.append_string(s, g_d74);
    e.append_buffer(buffer);
}

void Network_manager::get_send_message_all_event(MPL_event &e, rglString const &s)
{
    e.type = 0xd;
    Network_buffer buffer;
    buffer.append_string(s, g_d74);
    e.append_buffer(buffer);
}

void Network_manager::get_notify_change_team_event(MPL_event &e, int const &a, int const &b)
{
    e.type = 0xe;
    Network_buffer buffer;
    buffer.append_int(a, nb_0xfb_, g_d5c);
    buffer.append_int(b, nb_5_, g_d58);
    e.append_buffer(buffer);
}

void Network_manager::get_notify_change_troop_event(MPL_event &e, int const &a, int const &b)
{
    e.flag_218_ = 1;
    e.type = 0xf;
    Network_buffer buffer;
    buffer.append_int(a, nb_0xfb_, g_d5c);
    buffer.append_int(b, nb_b_, g_d04);
    e.append_buffer(buffer);
}

int Network_buffer::get_event_size_in_bits(MPL_event const &event) const
{
    return event.size_20c_ + 0x13;
}

// WBRE_EQUIV _ZN15Network_manager25get_set_horse_speed_eventER9MPL_eventRK7rglVec2: compiler codegen only (stack slot layout / frame size differ; serialized bits identical)
void Network_manager::get_set_horse_speed_event(MPL_event &e, rglVec2 const &param)
{
    e.flag_21c_ = 2;
    e.type = 0x18;
    Network_buffer buffer;
    unsigned int x = (unsigned int)((param.x + 5.0f) / 0.05f);
    unsigned int y = (unsigned int)((param.y + 5.0f) / 0.05f);
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, x, 10);
    buffer.num_bits_ += 10;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, y, 10);
    buffer.num_bits_ += 10;
    e.append_buffer(buffer);
}

void Network_manager::get_horse_retreat_event(MPL_event &e, int const &param)
{
    e.type = 0x13;
    Network_buffer buffer;
    unsigned int value = (unsigned int)param + 1;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, 10);
    buffer.num_bits_ += 10;
    e.append_buffer(buffer);
}

void Network_manager::get_add_kick_event(MPL_event &e, int const &param)
{
    e.type = 0x3a;
    Network_buffer buffer;
    unsigned int value = (unsigned int)param + 1;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, 10);
    buffer.num_bits_ += 10;
    e.append_buffer(buffer);
}

void Network_manager::get_request_server_info_event(MPL_event &e, int const &param)
{
    e.flag_21c_ = 1;
    e.type = 0x12;
    Network_buffer buffer;
    unsigned int value = (unsigned short)param;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, 16);
    buffer.num_bits_ += 16;
    e.append_buffer(buffer);
}

void Network_manager::get_request_to_join_denied_event(MPL_event &e, int const &param)
{
    e.type = 0x3f;
    Network_buffer buffer;
    {
        unsigned int value = 0;
        unsigned int bits = 1;
        append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, bits);
    }
    buffer.num_bits_ += 1;
    buffer.append_int(param, 32, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_add_jump_event(MPL_event &e, int const &param)
{
    e.flag_21c_ = 1;
    e.type = 0x17;
    Network_buffer buffer;
    unsigned int value = (unsigned int)param + 1;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, 10);
    buffer.num_bits_ += 10;
    e.append_buffer(buffer);
}

void Network_manager::get_module_server_2_int(MPL_event &e, unsigned int const &a, int const &b, int const &c)
{
    e.type = 0x24;
    Network_buffer buffer;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, a, 7);
    buffer.num_bits_ += 7;
    buffer.append_int(b, 32, 0);
    buffer.append_int(c, 32, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_module_server_3_int(MPL_event &e, unsigned int const &a, int const &b, int const &c,
                                              int const &d)
{
    e.type = 0x25;
    Network_buffer buffer(0);
    buffer.append_uint(a, 7, 0);
    buffer.append_int(b, 32, 0);
    buffer.append_int(c, 32, 0);
    buffer.append_int(d, 32, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_module_server_4_int(MPL_event &e, unsigned int const &a, int const &b, int const &c,
                                              int const &d, int const &f)
{
    e.type = 0x26;
    Network_buffer buffer(0);
    buffer.append_uint(a, 7, 0);
    buffer.append_int(b, 32, 0);
    buffer.append_int(c, 32, 0);
    buffer.append_int(d, 32, 0);
    buffer.append_int(f, 32, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_module_server_string(MPL_event &e, unsigned int const &a, rglString const &s)
{
    e.type = 0x27;
    Network_buffer buffer;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, a, 7);
    buffer.num_bits_ += 7;
    buffer.append_string(s, g_d74);
    e.append_buffer(buffer);
}

void Network_manager::get_module_client_string(MPL_event &e, unsigned int const &a, rglString const &s)
{
    e.type = 0xb;
    Network_buffer buffer;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, a, 7);
    buffer.num_bits_ += 7;
    buffer.append_string(s, g_d74);
    e.append_buffer(buffer);
}

void Network_manager::get_prop_instance_set_position_event(MPL_event &e, int const &a,
                                                           rglMatrix_frame const &m)
{
    e.type = 0x2e;
    Network_buffer buffer;
    buffer.append_int(a, g_cec, g_ce8);
    buffer.append_matrix_frame(m, g_c64, g_c60, g_c5c, g_c58, g_c54, g_c50);
    e.append_buffer(buffer);
}

void Network_manager::get_missile_stick_on_agent_event(MPL_event &e, int const &a, int const &b, int const &c,
                                                       rglMatrix_frame const &m)
{
    bool in_range = fabsf(m.o.x) < 10.0f && fabsf(m.o.y) < 10.0f && fabsf(m.o.z) < 10.0f;
    if (in_range)
    {
        e.type = 9;
        Network_buffer buffer(0);
        buffer.append_int(a, g_c9c, g_c98);
        buffer.append_int(b, g_d64, g_d60);
        buffer.append_int(c, g_c94, g_c90);
        buffer.append_matrix_frame(m, g_c7c, g_c78, g_c74, g_c58, g_c54, g_c50);
        e.append_buffer(buffer);
    }
    else
    {
        get_missile_make_invisible_event(e, a);
    }
}

void Network_manager::get_missile_stick_on_static_event(MPL_event &e, int const &param,
                                                        rglMatrix_frame const &m)
{
    if (m.o.x > -50.0f && m.o.y > -50.0f && m.o.z > -50.0f)
    {
        e.type = 8;
        Network_buffer buffer(0);
        buffer.append_int(param, g_c9c, g_c98);
        buffer.append_matrix_frame(m, g_c64, g_c60, g_c5c, g_c58, g_c54, g_c50);
        e.append_buffer(buffer);
    }
    else
    {
        get_missile_make_invisible_event(e, param);
    }
}

void Network_manager::get_missile_stick_on_shield_event(MPL_event &e, int const &a, int const &b,
                                                        rglMatrix_frame const &m)
{
    bool in_range = fabsf(m.o.x) < 10.0f && fabsf(m.o.y) < 10.0f && fabsf(m.o.z) < 10.0f;
    if (in_range)
    {
        e.type = 0xb;
        Network_buffer buffer(0);
        buffer.append_int(a, g_c9c, g_c98);
        buffer.append_int(b, g_d64, g_d60);
        buffer.append_matrix_frame(m, g_c7c, g_c78, g_c74, g_c58, g_c54, g_c50);
        e.append_buffer(buffer);
    }
    else
    {
        get_missile_make_invisible_event(e, a);
    }
}

void Network_manager::get_missile_stick_on_mission_object_event(MPL_event &e, int const &a, int const &b,
                                                                rglMatrix_frame const &m)
{
    bool near = fabsf(m.o.x) < 40.0f && fabsf(m.o.y) < 40.0f && fabsf(m.o.z) < 40.0f;
    if (near)
    {
        e.type = 0xa;
        Network_buffer buffer(0);
        buffer.append_int(a, g_c9c, g_c98);
        buffer.append_int(b, g_cec, g_ce8);
        buffer.append_matrix_frame(m, *reinterpret_cast<int const *>(0x1434c70),
                                   *reinterpret_cast<float const *>(0x1434c6c),
                                   *reinterpret_cast<float const *>(0x1434c68), g_c58, g_c54, g_c50);
        e.append_buffer(buffer);
    }
    else
    {
        get_missile_make_invisible_event(e, a);
    }
}

void Network_manager::get_start_stop_using_item_event(MPL_event &e, int const &a, int const &b)
{
    e.type = 0x10;
    Network_buffer buffer;
    buffer.append_int(a, g_cec, g_ce8);
    buffer.append_int(b, 1, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_change_class_leader_event(MPL_event &e, int const &a, int const &b)
{
    e.type = 0x39;
    Network_buffer buffer;
    unsigned int value = (unsigned int)a;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, 7);
    buffer.num_bits_ += 7;
    buffer.append_int(b, g_d64, g_d60);
    e.append_buffer(buffer);
}

void Network_manager::get_add_fall_event(MPL_event &e, int const &a, unsigned int const &b)
{
    e.flag_21c_ = 1;
    e.type = 0x3c;
    Network_buffer buffer;
    buffer.append_int(a, g_d64, g_d60);
    buffer.append_uint(b, 1, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_module_server_int(MPL_event &e, unsigned int const &a, int const &b)
{
    e.type = 0x23;
    Network_buffer buffer;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, a, 7);
    buffer.num_bits_ += 7;
    buffer.append_int(b, 32, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_module_client_int(MPL_event &e, unsigned int const &a, int const &b)
{
    e.type = 7;
    Network_buffer buffer;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, a, 7);
    buffer.num_bits_ += 7;
    buffer.append_int(b, 32, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_change_graphics_options_event(MPL_event &e, unsigned int const &a,
                                                        unsigned int const &b)
{
    e.type = 5;
    Network_buffer buffer;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, a, 2);
    buffer.num_bits_ += 2;
    buffer.append_uint(b, 1, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_module_client_2_int(MPL_event &e, unsigned int const &a, int const &b, int const &c)
{
    e.type = 8;
    Network_buffer buffer;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, a, 7);
    buffer.num_bits_ += 7;
    buffer.append_int(b, 32, 0);
    buffer.append_int(c, 32, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_module_client_3_int(MPL_event &e, unsigned int const &a, int const &b, int const &c,
                                              int const &d)
{
    e.type = 9;
    Network_buffer buffer(0);
    buffer.append_uint(a, 7, 0);
    buffer.append_int(b, 32, 0);
    buffer.append_int(c, 32, 0);
    buffer.append_int(d, 32, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_module_client_4_int(MPL_event &e, unsigned int const &a, int const &b, int const &c,
                                              int const &d, int const &f)
{
    e.type = 0xa;
    Network_buffer buffer(0);
    buffer.f6_ = 0;
    buffer.append_uint(a, 7, 0);
    buffer.append_int(b, 32, 0);
    buffer.append_int(c, 32, 0);
    buffer.append_int(d, 32, 0);
    buffer.append_int(f, 32, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_particle_system_burst_event(MPL_event &e, int const &a, rglMatrix_frame const &m,
                                                      float const &s)
{
    e.type = 0x2f;
    e.flag_218_ = 1;
    e.flag_21c_ = 1;
    Network_buffer buffer;
    buffer.append_int(a, g_cec, g_ce8);
    buffer.append_matrix_frame(m, g_c64, g_c60, g_c5c, g_c58, g_c54, g_c50);
    buffer.append_float(s, 17, g_c30, g_c34);
    e.append_buffer(buffer);
}

void Network_manager::get_make_sound_event(MPL_event &e, int const &a, int const &b, rglVec3 const &v,
                                           float const &f, int const &g)
{
    e.type = 0x14;
    e.flag_21c_ = g;
    Network_buffer buffer;
    if (module_ini_options.field_1b8)
        buffer.append_int(0, 1, 0);
    buffer.append_int(a, nb_e_, g_ce4);
    buffer.append_int(b, g_ce8, g_cdc);
    buffer.append_vec3(v, g_cd8, g_cd4, g_cd0);
    buffer.append_float(f, g_ccc, g_cc8, g_cc4);
    e.append_buffer(buffer);
}

void Network_manager::get_make_voice_event(MPL_event &e, int const &a, int const &b, int const &c,
                                           rglVec3 const &v, float const &f, int const &g)
{
    e.type = 0x15;
    e.flag_21c_ = g;
    Network_buffer buffer;
    buffer.append_int(a, g_d64, g_d60);
    buffer.append_int(b, nb_e_, g_ce0);
    buffer.append_int(c, g_ce4, g_cdc);
    buffer.append_vec3(v, g_cd8, g_cd4, g_cd0);
    buffer.append_float(f, g_ccc, g_cc8, g_cc4);
    e.append_buffer(buffer);
}

// WBRE_EQUIV _ZN15Network_manager25get_server_settings_eventER9MPL_eventRKiS3_S3_: compiler codegen only (store scheduling of local initialisers around Network_buffer construction; slots and behaviour identical)
void Network_manager::get_server_settings_event(MPL_event &e, int const &a, int const &b, int const &c)
{
    e.type = 1;
    Network_buffer buffer;
    {
        unsigned int value = a;
        unsigned int bits = 1;
        append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, bits);
    }
    buffer.num_bits_ += 1;
    buffer.append_uint(b, 2, 0);
    buffer.append_uint(c, 3, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_team_data_event(MPL_event &e, int const &team)
{
    e.type = 2;
    Network_buffer buffer;
    buffer.append_int(team, nb_5_, g_d58);
    buffer.append_uint((unsigned int)team_data[team][4], nb_a_, g_d54);
    buffer.append_int(team_data[team][0], g_d34, g_d30);
    buffer.append_int(team_data[team][2], g_d24, g_d20);
    buffer.append_uint((unsigned int)team_data[team][3], g_d1c, g_d18);
    buffer.append_uint((unsigned int)team_data[team][1], g_d2c, g_d28);
    e.append_buffer(buffer);
}

// WBRE_EQUIV _ZN15Network_manager27get_create_new_player_eventER9MPL_eventRKiRK9rglStringRKjS3_PKyS3_S3_RS9_: identical
// field widths, per-element 64-bit bit appends (word-wise vs the target's byte-wise inline loop), capacity
// growth and trailing appends; only register/frame allocation and the cold grow block's placement differ.
// Create-new-player event serialisation constants (kept file-local so the function
// stands alone for the equivalence checker).
static int const cnp_int_num_bits = -1;
static int const cnp_string_bits = 50;
static int const cnp_int2_bits = 10;
static int const cnp_int2_num_bits = -1;
static int const cnp_tail_num_bits = -1;

void Network_manager::get_create_new_player_event(MPL_event &e, int const &a, rglString const &b,
                                                  unsigned int const &c, int const &d,
                                                  unsigned long long const *e6, int const &f, int const &g,
                                                  unsigned long long const &h)
{
    e.type = 3;
    Network_buffer buffer;
    buffer.append_int(a, nb_0xfb_, cnp_int_num_bits);
    buffer.append_string(b, cnp_string_bits);
    buffer.append_uint(c, 1, 0);
    buffer.append_int(d, cnp_int2_bits, cnp_int2_num_bits);
    for (int i = 0; i < 4; i++)
    {
        int needed = buffer.num_bits_ + 64;
        if (needed > buffer.f1_)
        {
            while (needed > buffer.f1_)
                buffer.f1_ += buffer.f1_;
            unsigned char *p = new unsigned char[buffer.f1_ >> 3];
            int bytes = buffer.num_bits_ >> 3;
            if (buffer.num_bits_ & 7)
                bytes++;
            memcpy(p, buffer.ptr_, bytes);
            if (buffer.data_)
                operator delete(buffer.data_);
            buffer.data_ = p;
            buffer.ptr_ = p;
        }
        unsigned long long v = e6[i];
        network_buffer_append_bits_inline((unsigned int *)buffer.ptr_, buffer.bit_state_, (unsigned int)v,
                                          32);
        network_buffer_append_bits_inline((unsigned int *)buffer.ptr_, buffer.bit_state_,
                                          (unsigned int)(v >> 32), 32);
        buffer.num_bits_ += 64;
    }
    buffer.append_int(f, nb_5_, cnp_tail_num_bits);
    buffer.append_int(g, nb_b_, cnp_tail_num_bits);
    e.append_buffer(buffer);
}

// Request-to-join-granted event serialisation constants (kept file-local so the function
// stands alone for the equivalence checker).
static int const rtj_head_num_bits = -1;
static int const rtj_b_bits = 2;
static int const rtj_b_num_bits = 0;
static int const rtj_a_num_bits = 0;
static int const rtj_j_bits = 50;
static int const rtj_i_bits = 400;

extern void append_bits_to_buffer(unsigned char *dest, int &bit_state, void const *src, int num_bits);

// WBRE_EQUIV _ZN15Network_manager33get_request_to_join_granted_eventER9MPL_eventRKiS3_S3_RKjS3_S3_S3_S3_RK9rglStringS8_RKySA_: identical
// field widths, 64-bit bit appends via append_bits_to_buffer, capacity growth and string appends; only
// register/frame allocation and the cold grow call placement differ.
void Network_manager::get_request_to_join_granted_event(MPL_event &e, int const &a, int const &b,
                                                        int const &c, unsigned int const &d, int const &e5,
                                                        int const &f, int const &g, int const &h,
                                                        rglString const &i, rglString const &j,
                                                        unsigned long long const &k,
                                                        unsigned long long const &l)
{
    e.type = 0x3f;
    Network_buffer buffer;
    {
        unsigned int value = 1;
        unsigned int bits = 1;
        append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, bits);
    }
    buffer.num_bits_ += 1;
    buffer.append_int(a, nb_0xfb_, rtj_head_num_bits);
    buffer.append_int(b, rtj_b_bits, rtj_b_num_bits);
    buffer.append_uint16((unsigned short)c, 16, 0);
    buffer.append_uint(d, 32, 0);
    buffer.append_uint16((unsigned short)e5, 16, 0);
    {
        unsigned int v = f;
        buffer.append_uint(v, network_manager.nb_a_, rtj_a_num_bits);
    }
    {
        unsigned int v = g;
        buffer.append_uint(v, network_manager.nb_a_, rtj_a_num_bits);
    }
    buffer.append_int(h, 32, 0);
    buffer.ensure_capacity(buffer.num_bits_ + 64);
    append_bits_to_buffer(buffer.ptr_, buffer.bit_state_, &k, 64);
    buffer.num_bits_ += 64;
    buffer.ensure_capacity(buffer.num_bits_ + 64);
    append_bits_to_buffer(buffer.ptr_, buffer.bit_state_, &l, 64);
    buffer.append_string(j, rtj_j_bits);
    buffer.append_string(i, rtj_i_bits);
    e.append_buffer(buffer);
}

void Network_manager::get_player_data_event(MPL_event &e, int const &player)
{
    e.type = 4;
    Network_buffer buffer;
    buffer.append_int(player, nb_0xfb_, g_d5c);
    {
        int score = multiplayer_data.players[player].s0_;
        buffer.append_int(score, g_d14, g_d10);
    }
    {
        unsigned int value = multiplayer_data.players[player].s2_;
        buffer.append_uint(value, g_d08, g_d0c);
    }
    e.append_buffer(buffer);
}

void Network_manager::get_make_module_sound_event(MPL_event &e, int const &a, int const &b, int const &c,
                                                  rglVec3 const &v, float const &f, int const &g)
{
    e.type = 0x34;
    e.flag_21c_ = g;
    Network_buffer buffer;
    buffer.append_int(a, g_d64, g_d60);
    buffer.append_int(b, nb_e_, g_ce0);
    buffer.append_int(c, g_ce4, g_cdc);
    buffer.append_vec3(v, g_cd8, g_cd4, g_cd0);
    buffer.append_float(f, g_ccc, g_cc8, g_cc4);
    e.append_buffer(buffer);
}

void Network_manager::get_make_mission_object_sound_event(MPL_event &e, int const &a, int const &b,
                                                          int const &c)
{
    e.type = 0x14;
    Network_buffer buffer(0);
    buffer.append_int(1, 1, 0);
    buffer.append_int(a, g_mos_bits14, g_mos_bits0c);
    buffer.append_int(b, nb_e_, g_mos_bits0);
    buffer.append_int(c, g_mos_bits12, g_mos_bits0b);
    e.append_buffer(buffer);
}

void Network_manager::get_mob_hit_point_change_event(MPL_event &e, int const &a, int const &b,
                                                     rglMatrix_frame const &m, int const &c, int const &d)
{
    e.type = 0x30;
    Network_buffer buffer;
    buffer.append_int(a, g_cec, g_ce8);
    buffer.append_int(b, g_d64, g_d60);
    buffer.append_matrix_frame(m, g_c64, g_c60, g_c5c, g_c58, g_c54, g_c50);
    buffer.append_int(c, 14, -1000);
    buffer.append_int(d, 1, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_change_agent_modifier_event(MPL_event &e, int a, int b, float c)
{
    e.type = 0x33;
    Network_buffer buffer(0);
    buffer.append_int(b, g_d64, g_d60);
    buffer.append_int(a, 2, 0);
    buffer.append_float(c, 10, 0.0f, 0.01f);
    e.append_buffer(buffer);
}

// WBRE_EQUIV _ZN15Network_manager25get_setup_animation_eventER9MPL_eventRKiRK15rglMatrix_frameRKfS3_S8_: compiler codegen only (branch relaxation/padding, payload constants identical).
void Network_manager::get_setup_animation_event(MPL_event &e, int const &a, rglMatrix_frame const &m,
                                                float const &f, int const &g, float const &h)
{
    e.type = 0x2b;
    Network_buffer buffer;
    buffer.append_int(a, setup_int_bits, setup_int_num_bits);
    buffer.append_matrix_frame(m, setup_bits_0, setup_scale_0, setup_offset_0, setup_bits_1, setup_scale_1,
                               setup_offset_1);
    buffer.append_float(f, 17, setup_float_offset, setup_float_scale);
    if (g == 0)
    {
        buffer.append_uint(0u, 1, 0);
    }
    else
    {
        buffer.append_uint(1u, 1, 0);
        buffer.append_float(h, 20, setup_else_offset, setup_else_scale);
    }
    e.append_buffer(buffer);
}

void Network_manager::get_setup_continuous_animation_event(MPL_event &e, int const &a,
                                                           rglMatrix_frame const &m, rglMatrix_frame const &n,
                                                           float const &f, int const &g, float const &h)
{
    e.type = 0x2c;
    Network_buffer buffer(0);
    buffer.append_int(a, setup_int_bits, setup_int_num_bits);
    buffer.append_matrix_frame(m, setup_bits_0, setup_scale_0, setup_offset_0, setup_bits_1, setup_scale_1,
                               setup_offset_1);
    buffer.append_matrix_frame(n, setup_bits_0, setup_scale_0, setup_offset_0, setup_bits_1, setup_scale_1,
                               setup_offset_1);
    buffer.append_float(f, 17, setup_float_offset, setup_float_scale);
    if (g != 0)
    {
        buffer.append_uint(1u, 1, 0);
        buffer.append_float(h, 20, setup_else_offset, setup_else_scale);
    }
    else
    {
        buffer.append_uint(0u, 1, 0);
    }
    e.append_buffer(buffer);
}

void Network_manager::get_change_gold_event(MPL_event &e, unsigned int const &param)
{
    e.type = 0x1f;
    Network_buffer buffer;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, param, 17);
    buffer.num_bits_ += 17;
    e.append_buffer(buffer);
}

void Network_manager::get_module_server_message(MPL_event &e, unsigned int const &param)
{
    e.type = 0x22;
    Network_buffer buffer;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, param, 7);
    buffer.num_bits_ += 7;
    e.append_buffer(buffer);
}

void Network_manager::get_module_client_message(MPL_event &e, unsigned int const &param)
{
    e.type = 6;
    Network_buffer buffer;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, param, 7);
    buffer.num_bits_ += 7;
    e.append_buffer(buffer);
}

void Network_manager::get_viewing_presentation_event(MPL_event &e, unsigned int const &param)
{
    e.type = 0xf;
    Network_buffer buffer;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, param, 1);
    buffer.num_bits_ += 1;
    e.append_buffer(buffer);
}

static int const blood_int_bits = 10;
static int const blood_num_bits = -1;
static int const blood_vec_bits = 10;
static float const blood_vec_scale = -10.0f;
static float const blood_vec_offset = 0.02f;
static int const blood_pos_bits = 8;
static int const blood_flag_bits = 1;
static int const blood_float_bits = 12;
static float const blood_float_scale = 0.25f;
static float const blood_float_offset = 0.0f;
static int const blood_uint_bits = 2;
static int const blood_uint_num_bits = 0;

// WBRE_EQUIV _ZN15Network_manager43get_create_blood_stains_and_particles_eventER9MPL_eventRKiS3_RK7rglVec3S6_S6_RKfS3_: fails fuzz --runs 1500 --seed 0x9e3779b97f4a7c15 (run #343): call #7 differs: target=_ZN14Network_buffer12append_floatERKfR; was EQUIV: identical bit widths/constants, capacity check, position scaling, float and trailing uint; GCC only places the scratch locals 16 bytes lower and uses a smaller frame.
void Network_manager::get_create_blood_stains_and_particles_event(MPL_event &e, int const &a, int const &b,
                                                                  rglVec3 const &v1, rglVec3 const &v2,
                                                                  rglVec3 const &v3, float const &f,
                                                                  int const &c)
{
    e.flag_21c_ = 4;
    Network_buffer buffer;
    e.type = 0x1c;

    buffer.append_int(a, blood_int_bits, blood_num_bits);
    buffer.append_int(b, blood_int_bits, blood_num_bits);
    buffer.append_vec3(v1, blood_vec_bits, blood_vec_scale, blood_vec_offset);
    buffer.append_vec3(v2, blood_vec_bits, blood_vec_scale, blood_vec_offset);

    int needed = buffer.num_bits_ + 17;
    buffer.ensure_capacity(needed);
    unsigned int flag = 0;
    if (0.0f > v3.z)
        flag = 1;
    unsigned int x = (unsigned int)((v3.x + 1.02f) / 0.01f);
    unsigned int y = (unsigned int)((v3.y + 1.02f) / 0.01f);
    unsigned int z = (unsigned int)((v3.z + 1.02f) / 0.01f);
    unsigned int bits = blood_pos_bits;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.bit_state_, x, bits);
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.bit_state_, y, bits);
    bits = blood_flag_bits;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.bit_state_, flag, bits);
    buffer.num_bits_ += 17;

    int float_bits = blood_float_bits;
    buffer.append_float(f, float_bits, blood_float_offset, blood_float_scale);
    int uint_bits = blood_uint_bits;
    int uint_num_bits = blood_uint_num_bits;
    buffer.append_uint((unsigned int)c, uint_bits, uint_num_bits);
    e.append_buffer(buffer);
}

static __attribute__((noinline, cold)) void network_buffer_grow(Network_buffer &buffer, int const &needed)
{
    if (needed > buffer.f1_)
    {
        while (needed > buffer.f1_)
            buffer.f1_ += buffer.f1_;
        unsigned char *p = new unsigned char[buffer.f1_ >> 3];
        int bytes = buffer.num_bits_ >> 3;
        if (buffer.num_bits_ & 7)
            bytes++;
        memcpy(p, buffer.ptr_, bytes);
        if (buffer.data_)
            operator delete(buffer.data_);
        buffer.data_ = p;
        buffer.ptr_ = p;
    }
}

// WBRE_EQUIV _ZN15Network_manager23get_request_scene_eventER9MPL_eventRKiS3_: compiler codegen only (cold ensure-capacity block alignment and lea/movsx scheduling differ; serialized bits identical)
void Network_manager::get_request_scene_event(MPL_event &e, int const &a, int const &b)
{
    e.type = 0x15;
    Network_buffer buffer(0, 0);
    unsigned int value = (unsigned short)a;
    buffer.f6_ = 0;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, 16);
    buffer.num_bits_ += 16;

    int bv = b;
    buffer.ensure_capacity(buffer.num_bits_ + 16);
    value = (unsigned int)(short)bv + 1;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.bit_state_, value, 16);
    buffer.num_bits_ += 16;
    e.append_buffer(buffer);
}

// Serialises a scene-change request: the requester's scene id (as a 16-bit
// index + 1), then -- when a position payload is given -- a 10-bit count and
// that many bytes of raw position data.
// WBRE_EQUIV _ZN15Network_manager20get_send_scene_eventER9MPL_eventRKiPKhS3_: compiler codegen only (the
// target hoists the two append_uint16 argument stores above the null test and lays the cold blocks and stack
// slots differently); same fields, bit widths, capacity check and payload copy.
void Network_manager::get_send_scene_event(MPL_event &e, int const &a, unsigned char const *b, int const &c)
{
    e.flag_21c_ = 4;
    e.type = 0x3e;
    Network_buffer buffer(0, 0);
    buffer.f6_ = 0;
    {
        unsigned int value = (unsigned int)(short)a + 1;
        unsigned int bits = 16;
        append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, bits);
    }
    buffer.num_bits_ += 16;
    if (b != 0)
    {
        buffer.append_uint16((unsigned short)c, 10, 0);
        int bits = c * 8;
        int needed = buffer.num_bits_ + bits;
        if (needed > buffer.f1_)
        {
            while (needed > buffer.f1_)
                buffer.f1_ += buffer.f1_;
            unsigned char *p = new unsigned char[buffer.f1_ >> 3];
            int bytes = buffer.num_bits_ >> 3;
            if (buffer.num_bits_ & 7)
                bytes++;
            memcpy(p, buffer.ptr_, bytes);
            if (buffer.data_)
                operator delete(buffer.data_);
            buffer.data_ = p;
            buffer.ptr_ = p;
        }
        append_bits_to_buffer(buffer.ptr_, buffer.bit_state_, b, bits);
        buffer.num_bits_ += bits;
    }
    else
    {
        unsigned short value = 0;
        buffer.append_uint16(value, 10, 0);
    }
    e.append_buffer(buffer);
}

void Network_manager::get_delete_mission_object_event(MPL_event &e, int const &param)
{
    e.type = 0x11;
    Network_buffer buffer;
    unsigned int bits = 14;
    unsigned int value = (unsigned int)param;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, bits);
    buffer.num_bits_ += 14;
    e.append_buffer(buffer);
}

void Network_manager::get_missile_make_invisible_event(MPL_event &e, int const &param)
{
    e.type = 0xc;
    Network_buffer buffer;
    unsigned int bits = 10;
    unsigned int value = (unsigned int)param;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, bits);
    buffer.num_bits_ += 10;
    e.append_buffer(buffer);
}

void Network_manager::get_item_use_approve_event(MPL_event &e, int const &param)
{
    e.type = 0x2a;
    Network_buffer buffer;
    unsigned int bits = 14;
    unsigned int value = (unsigned int)param;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, bits);
    buffer.num_bits_ += 14;
    e.append_buffer(buffer);
}

void Network_manager::get_stop_animation_event(MPL_event &e, int const &param)
{
    e.type = 0x2d;
    Network_buffer buffer;
    unsigned int bits = 14;
    unsigned int value = (unsigned int)param;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, bits);
    buffer.num_bits_ += 14;
    e.append_buffer(buffer);
}

void Network_manager::get_pick_up_item_event(MPL_event &e, int const &param)
{
    e.type = 2;
    Network_buffer buffer;
    unsigned int bits = 14;
    unsigned int value = (unsigned int)param;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, bits);
    buffer.num_bits_ += 14;
    e.append_buffer(buffer);
}

void Network_manager::get_shoot_missile_event(MPL_event &e, int const &param)
{
    e.type = 4;
    Network_buffer buffer;
    unsigned int value = (unsigned int)param;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, 10);
    buffer.num_bits_ += 10;
    e.append_buffer(buffer);
}

void Network_manager::get_delete_agent_event(MPL_event &e, int const &param)
{
    e.type = 0x12;
    Network_buffer buffer;
    unsigned int value = (unsigned int)param + 1;
    append_bits_from_uint32_to_buffer((unsigned int *)buffer.inline_, buffer.bit_state_, value, 10);
    buffer.num_bits_ += 10;
    e.append_buffer(buffer);
}

static int const dead_int_bits = 10;
static int const dead_int_num_bits = -1;
static int const dead_uint_bits = 2;
static int const dead_uint_num_bits = 0;
static int const dead_extra_bits = 7;
static int const dead_extra_num_bits = -3;
static int const dead_two_bits = 9;
static int const dead_three_bits = 7;
static float const dead_vec_scale = -50.0f;
static float const dead_vec_offset = 0.05f;

// WBRE_EQUIV _ZN15Network_manager20get_agent_dead_eventER9MPL_eventRKiS3_S3_RKjRK7rglVec3S3_iS8_S3_S3_S3_S3_: identical field/width sequence and death-type switch; note the target's case 3 falls through into case 2 (it also appends d), and GCC lays the independent blocks out differently.
void Network_manager::get_agent_dead_event(MPL_event &e, int const &a, int const &b, int const &c,
                                           unsigned int const &death_type, rglVec3 const &v1, int const &d,
                                           int e2, rglVec3 const &v2, int const &f, int const &g,
                                           int const &h, int const &i)
{
    e.type = 0x0d;
    Network_buffer buffer;

    buffer.append_int(a, dead_int_bits, dead_int_num_bits);
    buffer.append_int(b, dead_int_bits, dead_int_num_bits);

    int bits = 5;
    int num_bits = 0;
    buffer.append_uint((unsigned int)c, bits, num_bits);
    buffer.append_uint(death_type, dead_uint_bits, dead_uint_num_bits);
    bits = 1;
    num_bits = 0;
    buffer.append_uint((unsigned int)f, bits, num_bits);

    if (f != 0)
    {
        buffer.append_int(g, dead_extra_bits, dead_extra_num_bits);
        buffer.append_int(h, dead_extra_bits, dead_extra_num_bits);
        buffer.append_int(i, dead_extra_bits, dead_extra_num_bits);
    }

    switch (death_type)
    {
    case 1:
        bits = 11;
        buffer.append_vec3(v1, bits, dead_vec_scale, dead_vec_offset);
        break;
    case 3:
        // Type 3 also carries d: the target falls through into case 2.
        buffer.append_int(e2, dead_three_bits, dead_int_num_bits);
        bits = 11;
        buffer.append_vec3(v2, bits, dead_vec_scale, dead_vec_offset);
        // fall through
    case 2:
        buffer.append_int(d, dead_two_bits, dead_int_num_bits);
        break;
    }
    e.append_buffer(buffer);
}

// Runs the dedicated server's network loop: pumps incoming commands, keeps the
// connection alive and sleeps a millisecond between rounds while connected.
void *communicate_as_server(void *)
{
    char *self = reinterpret_cast<char *>(&network_manager);
    while (*reinterpret_cast<bool *>(self + 0x59))
    {
        int count = 0;
        {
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
            } lock(*reinterpret_cast<rglCritical_section *>(self + 0x60));
            bool flag = false;
            void *host = *reinterpret_cast<void **>(self + 0xd0);
            while (true)
            {
                int received = mbnet_protocol_receive_incoming_commands(host, &flag);
                if (count >= 1000 || received <= 0)
                    break;
                count++;
            }
            mbnet_protocol_send_keep_alives_and_ping(*reinterpret_cast<void **>(self + 0xd0));
        }
        struct timespec ts;
        ts.tv_sec = 0;
        ts.tv_nsec = 1000000;
        nanosleep(&ts, nullptr);
    }
    network_manager.reset_network();
    *reinterpret_cast<void **>(self + 0xe8) = 0;
    return nullptr;
}

rglString Network_manager::mbnet_address_to_string(MBNetAddress const &addr)
{
    rglString result;
    result.append((unsigned char)addr.address);
    result.append('.');
    result.append((unsigned char)(addr.address >> 8) & 0xff);
    result.append('.');
    result.append((unsigned char)(addr.address >> 16));
    result.append('.');
    result.append((int)(addr.address >> 24));
    return result;
}

rglString Network_manager::send_http_request(rglString const &url)
{
    rglString result;
    HTTPRequest response;
    if (!Request::SendHTTP(rglString(url.char_p()), 0, 0, reinterpret_cast<HTTPRequest *>(&response), false))
        result = response;
    else
        result = "ERROR";
    return result;
}

rglString Network_manager::send_https_request(rglString const &url)
{
    rglString result;
    HTTPRequest response;
    if (!Request::SendHTTP(rglString(url.char_p()), 0, 0, reinterpret_cast<HTTPRequest *>(&response), true))
        result = response;
    else
        result = "ERROR";
    return result;
}

// Whether the address is in a private, link-local or loopback range
// (192.168/16, 10/8, 169.254/16, 127.0.0.1 or 172.16/12).
bool Network_manager::is_local_ip_address(rglString const &address)
{
    if (address.begins_with(rglString("192.168.")) || address.begins_with(rglString("10.")) ||
        address.begins_with(rglString("169.254.")) || address.begins_with(rglString("127.0.0.1")))
        return true;
    if (!address.begins_with(rglString("172.")))
        return false;
    return address.begins_with(rglString("172.16.")) || address.begins_with(rglString("172.17.")) ||
           address.begins_with(rglString("172.18.")) || address.begins_with(rglString("172.19.")) ||
           address.begins_with(rglString("172.20.")) || address.begins_with(rglString("172.21.")) ||
           address.begins_with(rglString("172.22.")) || address.begins_with(rglString("172.23.")) ||
           address.begins_with(rglString("172.24.")) || address.begins_with(rglString("172.25.")) ||
           address.begins_with(rglString("172.26.")) || address.begins_with(rglString("172.27.")) ||
           address.begins_with(rglString("172.28.")) || address.begins_with(rglString("172.29.")) ||
           address.begins_with(rglString("172.30.")) || address.begins_with(rglString("172.31."));
}
