// Server_network (multiplayer server).

#include "../../include/rgl_math.h"

class MPL_event
{
  public:
    MPL_event();
    char pad[0x228];
};

struct Multiplayer_data
{
    char pad[0xfdb5c4];
};
extern Multiplayer_data multiplayer_data;

class Network_player
{
  public:
    void add_event_to_send(const MPL_event &e);
    char pad_[0x103c8];
};
extern Network_player network_players[251];

extern void *cur_game;

extern void item_use_action(const int &x);

class Server_network
{
  public:
    Server_network();
    void reset();
    void add_auth_code(const int &code);
    bool is_auth_code_valid(const int &code);
    void broadcast_event_to_players_on_map(const MPL_event &event);
    float get_network_player_priority_multiplier(const int &a, const int &b) const;
    void process_viewing_presentation_event(const int &player_idx, const unsigned int &value);
    void item_use_approved(const int &param);

  private:
    int table_data;
    int table_index_a;
    int table_index_b;
    double range_min;
    int state;
    void *ptr_a;
    void *ptr_b;
    void *ptr_c;
    void *ptr_d;
    void *ptr_e;
    void *ptr_f;
    int auth_codes[10];
    int auth_code_pos;
};

#define PCHAR(idx, off) *(char *)((char *)&multiplayer_data + (long long)(idx) * 0x103c8 + (off))

Server_network::Server_network()
{
    ptr_a = 0;
    ptr_b = 0;
    ptr_c = 0;
    ptr_d = 0;
    ptr_e = 0;
    ptr_f = 0;
    range_min = -1000.0;
    table_data = 100000000;
    table_index_a = 0x1c48;
    table_index_b = 0x1c49;
    state = 0;
    for (int i = 0; i < 10; i++)
        auth_codes[i] = 0;
    auth_code_pos = 0;
}

void Server_network::reset()
{
    state = 0;
    range_min = -1000.0;
    for (int i = 0; i < 10; i++)
        auth_codes[i] = 0;
    auth_code_pos = 0;
}

void Server_network::add_auth_code(const int &code)
{
    auth_codes[auth_code_pos] = code;
    auth_code_pos++;
    if (auth_code_pos >= 10)
        auth_code_pos = 0;
}

bool Server_network::is_auth_code_valid(const int &code)
{
    int *p = auth_codes;
    while (*p < 1 || *p != code)
    {
        ++p;
        if (p == auth_codes + 10)
            return false;
    }
    return true;
}

void Server_network::broadcast_event_to_players_on_map(const MPL_event &event)
{
    for (Network_player *p = network_players; p != network_players + 249; p++)
        p->add_event_to_send(event);
}

float Server_network::get_network_player_priority_multiplier(const int &a, const int &b) const
{
    return 1000.0f;
}

void Server_network::process_viewing_presentation_event(const int &player_idx, const unsigned int &value)
{
    PCHAR(player_idx, 0x158 + 0xf558) = (value != 0);
}

void Server_network::item_use_approved(const int &param)
{
    if (*(char *)((char *)cur_game + 0x768) == 0)
        return;
    item_use_action(param);
}
