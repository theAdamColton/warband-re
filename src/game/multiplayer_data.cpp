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

class Multiplayer_data
{
    char pad[0xfdb5c4];

  public:
    void disconnect_player_later(const int &player_idx);
    int get_player_with_agent_id(const int &agent_id);
};

extern Multiplayer_data multiplayer_data;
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
