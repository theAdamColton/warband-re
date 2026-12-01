// Multiplayer_data out-of-line methods.

#include <vector>

struct rglVec2
{
    float x;
    float y;
};

struct rglVec3
{
    float x;
    float y;
    float z;
    float w;
};

class rglString
{
  public:
    rglString &operator=(char const *s);
    void append(int const &value);
    int cursor;
    char *data;
    int capacity;
    int length;
    char inline_storage[24];
};

class MPL_event
{
  public:
    MPL_event();
    char pad[0x228];
};

class rglCritical_section
{
  public:
    void enter(bool nested);
    void leave(bool nested);
};

class Network_manager
{
    char pad_0[0x59];
    bool connected;
    char pad_5a[0x60 - 0x5a];

  public:
    rglCritical_section cs; // 0x60
    void ensure_server_table_size(const int &map_index, const int &size);
    void get_server_kick_event(MPL_event &event);
    void get_server_settings_event(MPL_event &event, const int &a, const int &b, const int &c);
    void get_notify_change_troop_event(MPL_event &event, const int &a, const int &b);
    void get_notify_change_team_event(MPL_event &event, const int &a, const int &b);
    void disconnect();
};

struct Basic_game
{
    char pad_0[0x7e30];
    int mode; // 0x7e30
    char pad_7e34[0x829c - 0x7e34];
    int table_sizes[64]; // 0x829c
};

class Multiplayer_data
{
    char pad[0xfdb5c4];

  public:
    void disconnect_player_later(const int &player_idx);
    int get_player_with_agent_id(const int &agent_id);
};

extern Multiplayer_data multiplayer_data;
extern Network_manager network_manager;
extern Basic_game basic_game;
extern unsigned long rgl_cur_msec[5];
extern unsigned int vc_rand_seed;

void Multiplayer_data::disconnect_player_later(const int &player_idx)
{
    long long offset = (long long)player_idx * 0x103c8;
    char *base = (char *)this + offset + 0x170;
    *(char *)((char *)this + offset + 0x178) = 1;
    int msec_idx = *(int *)(base + 0x10);
    *(long long *)(base + 0x18) = (long long)rgl_cur_msec[msec_idx] + 300000;
}

int Multiplayer_data::get_player_with_agent_id(const int &agent_id)
{
    char *p = this->pad + 0x158;
    int i = 0;
    while (i < 250)
    {
        if (*(int *)p == 2 && *(int *)(p + 0xf384) == agent_id)
            return i;
        i++;
        p += 0x103c8;
    }
    return -1;
}
