// Reconstructed Client_network: multiplayer client-side network state.

#ifndef WBRE_CLIENT_NETWORK_H
#define WBRE_CLIENT_NETWORK_H

#include "basic_game.h"
#include "rgl_math.h"

#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_snprintf.h"

class Network_player;
class Network_buffer;

// Control inputs an agent sends to the server; mirrors the agent's look/flag
// block verbatim (copied as a 0x25-byte block by client_produce_outputs...).
struct __attribute__((packed)) Control_rec
{
    float look_yaw_extra;        // 0x00
    rglVec3 look_dir;            // 0x04
    float look_turn_rate;        // 0x14
    float look_turn_time;        // 0x18
    unsigned int agent_flags_lo; // 0x1c
    unsigned int agent_flags_hi; // 0x20
    bool face_look_dir;          // 0x24

    void set_default()
    {
        look_turn_rate = 0.0f;
        look_turn_time = 0.0f;
        agent_flags_lo = 0;
        agent_flags_hi = 0;
        look_dir.x = 0.0f;
        look_dir.y = 1.0f;
        look_dir.z = 0.0f;
        look_yaw_extra = 0.0f;
    }
};

struct Client_float2
{
    float x;
    float y;
};

class Client_network
{
  public:
    void client_produce_outputs_to_multiplayer_all();
    bool send_actions_to_server(int const &player, bool alive, Control_rec const &control);
    void apply_player_movement_data();
    void disconnect_player_immediate(int const &player_no);
    void network_client_process_incoming_packet(int const &player, Network_buffer &buf, bool const &flag);
    void client_consume_inputs_from_multiplayer(bool const &flag);
    void read_player_movement_data(Network_buffer &buf);
    void reset_table_data_to_default(int const &table, int const &index);

    void set_download_file(rglString const &name)
    {
        m_10 = name;
        char buf[0x200];
        rgl_snprintf(buf, sizeof buf, "%s.sco", name.char_p());
        int size = sizeof buf;
        basic_game.fill_personal_scenes_filename(buf, size);
        m_a8 = buf;
        m_148 = m_140;
        m_158 = 0;
        m_15c = -1.0f;
        m_178 = true;
        m_168 = m_160;
    }

    char pad_0[0x10];    // 0x0000
    rglString m_10;      // 0x0010 download base name
    rglString m_a8;      // 0x00a8 download scene filename
    Client_float2 m_140; // 0x0140
    Client_float2 m_148; // 0x0148
    char pad_150[0x8];   // 0x0150
    int m_158;           // 0x0158
    float m_15c;         // 0x015c
    Client_float2 m_160; // 0x0160
    Client_float2 m_168; // 0x0168
    char pad_170[0x8];
    bool m_178; // 0x0178
};

extern int client_network_0x40f33e0;
extern int client_network_0x40f33f8;
extern Network_player network_players[];

#endif
