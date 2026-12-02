// Multiplayer_data out-of-line methods.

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
    char data_[20];
};

class rglCritical_section
{
  public:
    void enter(bool nested);
    void leave(bool nested);
    char pad_[48];
};

class Network_manager
{
  public:
    void ensure_server_table_size(const int &a, const int &b);
    char pad_0[0x60];
    rglCritical_section crit_;
    char pad_end_[8];
};

extern Network_manager network_manager;

struct Basic_game
{
    char pad_[0x829c];
    int server_table_widths[4];
};

extern Basic_game basic_game;

class Multiplayer_data
{
    char pad[0xfdb300];
    void *tables_[12];
    rglString server_name_;
    int server_name_initialized_;
    char pad_end_[0xfdb5c4 - 0xfdb378];

  public:
    void init_server_name();
    void edit_server_value_without_update(const int &a, const int &b, const int &c, const int &val);
    void edit_server_value_without_update(const int &a, const int &b, const int &c, const rglVec3 &v);
    rglVec3 get_server_vec3_value(const int &a, const int &b, const int &c) const;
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

void Multiplayer_data::init_server_name()
{
    if (server_name_initialized_ == 0)
    {
        server_name_ = "Server";
        vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
        int val = (vc_rand_seed >> 16) & 0x7fff;
        server_name_.append(val % 9999 + 1);
    }
}
