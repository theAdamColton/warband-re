// Reconstructed Client_network: multiplayer client-side network state.

#ifndef WBRE_CLIENT_NETWORK_H
#define WBRE_CLIENT_NETWORK_H

#include "basic_game.h"

#include "../src/rgl/rgl_string.h"

class Network_player;

struct Client_float2
{
    float x;
    float y;
};

int rgl_snprintf(char *buf, unsigned long size, const char *fmt, ...);

class Client_network
{
  public:
    void apply_player_movement_data();
    void disconnect_player_immediate(int const &player_no);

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

extern int client_network_0x40f33f8;
extern Network_player network_players[];

#endif
