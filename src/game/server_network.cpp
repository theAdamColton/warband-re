// Server_network (multiplayer server).

class MPL_event;

// Size pinned to 0x103c8 by the player-array walks in
// broadcast_event_to_players_on_map / can_view_message; members not yet
// reconstructed.
class Network_player
{
  public:
    void add_event_to_send(const MPL_event &e);

  private:
    char pad_[0x103c8];
};

// Static per-slot player array (249 slots); unexported in the binary.
extern Network_player network_players[249];

class Server_network
{
  public:
    Server_network();
    void reset();
    void add_auth_code(const int &code);
    bool is_auth_code_valid(const int &code);
    void broadcast_event_to_players_on_map(const MPL_event &event);
    float get_network_player_priority_multiplier(const int &a, const int &b) const;

  private:
    int table_data;     // 0x0: default 100000000
    int table_index_a;  // 0x4: default 0x1c48
    int table_index_b;  // 0x8: default 0x1c49
    double range_min;   // 0x10: default -1000.0
    int state;          // 0x18: default 0
    void *ptr_a;        // 0x20: default 0
    void *ptr_b;        // 0x28: default 0
    void *ptr_c;        // 0x30: default 0
    void *ptr_d;        // 0x38: default 0
    void *ptr_e;        // 0x40: default 0
    void *ptr_f;        // 0x48: default 0
    int auth_codes[10]; // 0x50: ring buffer
    int auth_code_pos;  // 0x78
};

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
