// Network_manager: reconstructed event/serialization methods.
//
// The getters build a scratch Network_buffer, append the serialised event
// payload into it, then fold it into the MPL_event. MPL_event's 16-bit type
// tag lives at offset 0x8 (the leading 8 bytes are opaque) and it carries two
// further int flags at 0x218/0x21c that some setters set. Network_buffer is a
// 0x608-byte small buffer: two ints, 0x5e0 bytes inline, a data pointer, a
// write pointer, two ints and a trailing pointer; its inline ctor/dtor and the
// append_* methods are what the out-of-line getters emit around the calls.

#include "../../include/rgl_math.h"

class rglString
{
  public:
    rglString();
    rglString(char const *s);
    rglString &operator=(rglString const &s);
    ~rglString();
    void append(int const &value);
    char const *char_p();
};

class MPL_event;

class Network_buffer
{
  public:
    Network_buffer() : f0_(0), f1_(0x2ee0), data_(0), ptr_(inline_)
    {
        bit_state_ = 0;
        num_bits_ = 0;
        f6_ = 0;
    }
    ~Network_buffer()
    {
        if (data_)
            operator delete(data_);
    }
    void append_int(int const &value, int const &bits, int const &num_bits);
    void append_uint(unsigned int const &value, int const &bits, int const &num_bits);
    void append_float(float const &value, int const &bits, float const &scale, float const &offset);
    void append_vec3(rglVec3 const &v, int const &bits, float const &scale, float const &offset);
    void append_string(rglString const &s, int const &bits);
    void append_matrix_frame(rglMatrix_frame const &m, int const &b0, float const &s0, float const &o0,
                             int const &b1, float const &s1, float const &o1, int const &b2);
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
    char f0_[8];
    unsigned short type; // 0x8
    char pad_a[0x20c - 0xA];
    int size_20c_; // 0x20c
    char pad_210[0x218 - 0x210];
    int flag_218_; // 0x218
    int flag_21c_; // 0x21c
    char pad_220[0x228 - 0x220];
};

struct Mission
{
    void multiplayer_callback_write_agent_to_buffer(int agent, Network_buffer &buf);
    void multiplayer_callback_write_missile_to_buffer(int missile, Network_buffer &buf);
};
extern Mission *cur_mission;
extern void append_bits_from_uint32_to_buffer(unsigned int *inline_, int &bit_state,
                                              unsigned int const &value, unsigned int const &num_bits);
extern unsigned int vc_rand_seed;
extern char g_net_flag;
// Serialisation bit-width constants (DAT_01434xxx), passed by reference.
extern int g_d5c;
extern int g_d64;
extern int g_d60;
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
extern int g_d74;

class Network_manager
{
  public:
    Network_manager();
    ~Network_manager();
    void disconnect();
    void stop_network_and_server_search();
    bool network_thread_active();
    int get_new_session_id() const;
    void init_num_bits_required();
    void start_server_search();
    void send_unreliable_packet_to_player(void *player, void *data, unsigned int size);
    void mbnet_address_to_string(rglString &s, void *addr);
    void send_http_request(rglString const &url);
    void send_https_request(rglString const &url);
    void ensure_server_table_size(unsigned int size);
    void ensure_server_player_agent_data_size(unsigned int size);

    void get_clear_scene_event(MPL_event &e);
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
    void get_change_rider_agent_id_event(MPL_event &e, int const &a, int const &b);
    void get_assign_player_to_agent_event(MPL_event &e, int const &a, int const &b);
    void get_send_message_team_server_event(MPL_event &e, int const &a, rglString const &s);
    void get_send_message_all_server_event(MPL_event &e, int const &a, rglString const &s);
    void get_send_message_team_event(MPL_event &e, rglString const &s);
    void get_send_message_all_event(MPL_event &e, rglString const &s);
    void get_notify_change_team_event(MPL_event &e, int const &a, int const &b);
    void get_notify_change_troop_event(MPL_event &e, int const &a, int const &b);

    void get_change_gold_event(MPL_event &e, unsigned int const &param);
    void get_viewing_presentation_event(MPL_event &e, unsigned int const &param);
    void get_delete_mission_object_event(MPL_event &e, int const &param);
    void get_missile_make_invisible_event(MPL_event &e, int const &param);
    void get_item_use_approve_event(MPL_event &e, int const &param);
    void get_stop_animation_event(MPL_event &e, int const &param);
    void get_pick_up_item_event(MPL_event &e, int const &param);
    void get_shoot_missile_event(MPL_event &e, int const &param);
    void get_delete_agent_event(MPL_event &e, int const &param);
    void get_horse_retreat_event(MPL_event &e, int const &param);
    void get_add_kick_event(MPL_event &e, int const &param);
    void get_request_server_info_event(MPL_event &e, int const &param);
    void get_add_jump_event(MPL_event &e, int const &param);
    void get_module_server_int(MPL_event &e, unsigned int const &a, int const &b);
    void get_module_client_int(MPL_event &e, unsigned int const &a, int const &b);
    void get_module_server_string(MPL_event &e, unsigned int const &a, rglString const &s);
    void get_module_client_string(MPL_event &e, unsigned int const &a, rglString const &s);
    void get_start_stop_using_item_event(MPL_event &e, int const &a, int const &b);
    void get_change_class_leader_event(MPL_event &e, int const &a, int const &b);
    void get_add_fall_event(MPL_event &e, int const &a, unsigned int const &b);
    void get_prop_instance_set_position_event(MPL_event &e, int const &a, rglMatrix_frame const &m);

  private:
    char pad_0[0x38];
    int nb_0xfb_;
    int nb_5_;
    int nb_a_;
    int nb_b_;
    int nb_c_;
    int nb_d_;
    int nb_e_;
    int nb_f_;
    char pad_58[0x59 - 0x58];
    bool connected;
    char pad_5a[0xe8 - 0x5a];
    void *thread_; // 0xe8
};

void Network_manager::disconnect()
{
    connected = false;
}

void Network_manager::stop_network_and_server_search()
{
    connected = 0;
    g_net_flag = 0;
}

bool Network_manager::network_thread_active()
{
    return thread_ != 0;
}

void Network_manager::get_clear_scene_event(MPL_event &e)
{
    e.type = 0x29;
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
    Network_buffer buffer;
    buffer.append_int(param, g_c9c, g_c98);
    cur_mission->multiplayer_callback_write_missile_to_buffer(param, buffer);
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
