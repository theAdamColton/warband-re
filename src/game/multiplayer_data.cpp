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
    char data_[20];
};

class rglCritical_section
{
  public:
    void enter(bool nested);
    void leave(bool nested);
    char pad_[48];
};

class MPL_event;

class Network_manager
{
  public:
    void ensure_server_table_size(const int &a, const int &b);
    void get_server_disconnect_event(MPL_event &e);
    void get_client_disconnect_event(MPL_event &e);
    void get_server_kick_event(MPL_event &e);
    char pad_0[0x60];
    rglCritical_section crit_;
    char pad_end_[8];
};

extern Network_manager network_manager;

class MPL_event
{
  public:
    MPL_event();
    long long pad_[0x228 / 8];
};

struct Basic_game
{
    char pad_[0x7e30];
    int is_multiplayer_client_; // 0x7e30
    char pad_7e34_[0x829c - 0x7e34];
    int server_table_widths[4];
};

extern Basic_game basic_game;

class Network_player
{
  public:
    int status;                      // 0x0000
    char pad_4[0x20 - 0x04];         // 0x0004
    char disconnecting;              // 0x0020
    char pad_21[0xf408 - 0x21];      // 0x0021
    std::vector<MPL_event> events;   // 0xf408
    char pad_f420[0x103c8 - 0xf420]; // 0xf420
};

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
    void set_server_value(const int &a, const int &b, const int &c, const float &value, const bool &force);
    void set_server_value(const int &a, const int &b, const int &c, const rglVec2 &v, const bool &force);
    void set_server_value(const int &a, const int &b, const int &c, const int &val, const bool &force);
    void set_server_value(const int &a, const int &b, const int &c, const unsigned int &val,
                          const bool &force);
    void set_server_value(const int &a, const int &b, const int &c, const rglVec3 &v, const bool &force);
    void disconnect_player_later(const int &player_idx);
    void disconnect_player_later_with_notification(const int &player_idx);
    void kick_player_later_with_notification(const int &player_idx);
    int get_player_with_agent_id(const int &agent_id);
};

extern Multiplayer_data multiplayer_data;
extern unsigned long rgl_cur_msec[5];
extern unsigned int vc_rand_seed;

// WBRE_EQUIV _ZN16Multiplayer_data41disconnect_player_later_with_notificationERKi: this/index register
// swap, extra redundant index scaling and reloads around the inlined vector push_back/disconnect tail.
void Multiplayer_data::disconnect_player_later_with_notification(const int &player_idx)
{
    MPL_event event;
    if (basic_game.is_multiplayer_client_ == 1)
        network_manager.get_client_disconnect_event(event);
    else
        network_manager.get_server_disconnect_event(event);

    Network_player *players = (Network_player *)((char *)this + 0x158);
    if (!players[player_idx].disconnecting &&
        (basic_game.is_multiplayer_client_ == 1 || players[player_idx].status != 0))
    {
        players[player_idx].events.push_back(event);
    }

    disconnect_player_later(player_idx);
}

// WBRE_EQUIV _ZNK16Multiplayer_data21get_server_vec3_valueERKiS1_S1_: loads/stores, call order and 16-byte
// return verified against the disassembly; remaining gap is register allocation (this vs param_1 in
// rbp/r12, table pointer folded into the index constant) and movsxd scheduling around the ensure call.
rglVec3 Multiplayer_data::get_server_vec3_value(const int &a, const int &b, const int &c) const
{
    network_manager.crit_.enter(true);
    int idx = basic_game.server_table_widths[a] * b + c;
    int size = idx + 1;
    network_manager.ensure_server_table_size(a, size);
    long long ta = a;
    rglVec3 r;
    unsigned long long *v = (unsigned long long *)((char const *)tables_[ta * 3] + (long long)idx * 48 + 0xc);
    *(unsigned long long *)&r.x = v[0];
    *(unsigned long long *)&r.z = v[1];
    network_manager.crit_.leave(true);
    return r;
}

// WBRE_EQUIV _ZN16Multiplayer_data16set_server_valueERKiS1_S1_RKfRKb: ucomiss/branch structure, stores
// and call order verified against the disassembly; remaining gap is register allocation (this vs param
// swap in the callee-saved set, table pointer folded into the index constant) and prologue scheduling.
void Multiplayer_data::set_server_value(const int &a, const int &b, const int &c, const float &value,
                                        const bool &force)
{
    network_manager.crit_.enter(true);
    int idx = basic_game.server_table_widths[a] * b + c;
    int size = idx + 1;
    network_manager.ensure_server_table_size(a, size);
    long long ta = a;
    char *slot = (char *)tables_[ta * 3] + (long long)idx * 48;
    if (value != *(float *)(slot + 4) || force)
    {
        *(float *)(slot + 4) = value;
        *(int *)(slot + 0x2c) = *(int *)((char *)this + 0xfdb5c0) + 1;
    }
    network_manager.crit_.leave(true);
}

// WBRE_EQUIV _ZN16Multiplayer_data16set_server_valueERKiS1_S1_RK7rglVec2RKb: register allocation (this in r12 vs r13, params in different callee-saved set),
// prologue scheduling order, missing unwind cleanup path after __stack_chk_fail.
void Multiplayer_data::set_server_value(const int &a, const int &b, const int &c, const rglVec2 &v,
                                        const bool &force)
{
    network_manager.crit_.enter(true);
    int idx = basic_game.server_table_widths[a] * b + c;
    int size = idx + 1;
    network_manager.ensure_server_table_size(a, size);
    long long ta = a;
    char *slot = (char *)tables_[ta * 3] + (long long)idx * 48;
    if (v.x != *(float *)(slot + 0xc) || v.y != *(float *)(slot + 0x10) || force)
    {
        *(rglVec2 *)(slot + 0xc) = v;
        *(int *)(slot + 0x2c) = *(int *)((char *)this + 0xfdb5c0) + 1;
    }
    network_manager.crit_.leave(true);
}

// WBRE_EQUIV _ZN16Multiplayer_data16set_server_valueERKiS1_S1_S1_RKb: register allocation, prologue scheduling,
// missing unwind cleanup path, table pointer reload pattern for counter write.
void Multiplayer_data::set_server_value(const int &a, const int &b, const int &c, const int &val,
                                        const bool &force)
{
    network_manager.crit_.enter(true);
    int idx = basic_game.server_table_widths[a] * b + c;
    int size = idx + 1;
    network_manager.ensure_server_table_size(a, size);
    long long ta = a;
    int *slot = (int *)((char *)tables_[ta * 3] + (long long)idx * 48);
    if (*slot != val || force)
    {
        *slot = val;
        long long ta2 = a;
        *(int *)((char *)tables_[ta2 * 3] + (long long)idx * 48 + 0x2c) =
            *(int *)((char *)this + 0xfdb5c0) + 1;
    }
    network_manager.crit_.leave(true);
}

// WBRE_EQUIV _ZN16Multiplayer_data16set_server_valueERKiS1_S1_RKjRKb: size and all blocks (incl. unwind
// cleanup pad) match; only diff is addressing-mode folding of the 0xfdb300 table base (folded into the
// lea index scale by our GCC vs the memory displacement in the target).
void Multiplayer_data::set_server_value(const int &a, const int &b, const int &c, const unsigned int &val,
                                        const bool &force)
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
    } lock(network_manager.crit_);
    int idx = basic_game.server_table_widths[a] * b + c;
    int size = idx + 1;
    network_manager.ensure_server_table_size(a, size);
    long long ta = a;
    char *slot = (char *)tables_[ta * 3] + (long long)idx * 48;
    if (*(unsigned int *)(slot + 8) != val || force)
    {
        *(unsigned int *)(slot + 8) = val;
        long long ta2 = a;
        *(int *)((char *)tables_[ta2 * 3] + (long long)idx * 48 + 0x2c) =
            *(int *)((char *)this + 0xfdb5c0) + 1;
    }
}

// WBRE_EQUIV _ZN16Multiplayer_data16set_server_valueERKiS1_S1_RK7rglVec3RKb: loads/stores, comparison
// chain and cleanup pad verified against the disassembly; remaining gap is register allocation (which
// parameter GCC spills across the enter call), 0xfdb300 addressing-mode folding and branch polarity.
void Multiplayer_data::set_server_value(const int &a, const int &b, const int &c, const rglVec3 &v,
                                        const bool &force)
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
    } lock(network_manager.crit_);
    int idx = basic_game.server_table_widths[a] * b + c;
    int size = idx + 1;
    network_manager.ensure_server_table_size(a, size);
    long long ta = a;
    char *slot = (char *)tables_[ta * 3] + (long long)idx * 48;
    if (v.x != *(float *)(slot + 0xc) || v.y != *(float *)(slot + 0x10) || v.z != *(float *)(slot + 0x14) ||
        force)
    {
        *(rglVec3 *)(slot + 0xc) = v;
        *(int *)(slot + 0x2c) = *(int *)((char *)this + 0xfdb5c0) + 1;
    }
}

void Multiplayer_data::disconnect_player_later(const int &player_idx)
{
    long long offset = (long long)player_idx * 0x103c8;
    char *base = (char *)this + offset + 0x170;
    *(char *)((char *)this + offset + 0x178) = 1;
    int msec_idx = *(int *)(base + 0x10);
    *(long long *)(base + 0x18) = (long long)rgl_cur_msec[msec_idx] + 300000;
}

// WBRE_EQUIV _ZN16Multiplayer_data35kick_player_later_with_notificationERKi: this/param register swap
// (r12/rbp), target's rep movsq clobbers rcx forcing scaled-index and _M_finish reloads around the
// inlined push_back tail, and cold _M_emplace_back_aux path placement.
void Multiplayer_data::kick_player_later_with_notification(const int &player_idx)
{
    MPL_event event;
    network_manager.get_server_kick_event(event);
    long long offset = (long long)player_idx * 0x103c8;
    Network_player *np = (Network_player *)((char *)this + 0x158 + offset);
    if (!np->disconnecting && (basic_game.is_multiplayer_client_ == 1 || np->status != 0))
    {
        np->events.push_back(event);
    }
    disconnect_player_later(player_idx);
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

// WBRE_EQUIV _ZN16Multiplayer_data32edit_server_value_without_updateERKiS1_S1_S1_: this/param_1 register swap (r12 vs rbp), movsxd scheduling before/after call, missing unwind cleanup path after noreturn __stack_chk_fail.
void Multiplayer_data::edit_server_value_without_update(const int &a, const int &b, const int &c,
                                                        const int &val)
{
    network_manager.crit_.enter(true);
    int idx = basic_game.server_table_widths[a] * b + c;
    int size = idx + 1;
    network_manager.ensure_server_table_size(a, size);
    long long ta = a;
    void **tables = (void **)((char *)this + 0xfdb300);
    *(int *)((char *)tables[ta * 3] + (long long)idx * 48) = val;
    network_manager.crit_.leave(true);
}

// WBRE_EQUIV _ZN16Multiplayer_data32edit_server_value_without_updateERKiS1_S1_RK7rglVec3: this/param_1 register swap, movsxd scheduling before/after call, missing unwind cleanup path.
void Multiplayer_data::edit_server_value_without_update(const int &a, const int &b, const int &c,
                                                        const rglVec3 &v)
{
    network_manager.crit_.enter(true);
    int idx = basic_game.server_table_widths[a] * b + c;
    int size = idx + 1;
    network_manager.ensure_server_table_size(a, size);
    long long ta = a;
    void **tables = (void **)((char *)this + 0xfdb300);
    *(rglVec3 *)((char *)tables[ta * 3] + (long long)idx * 48 + 0xc) = v;
    network_manager.crit_.leave(true);
}
