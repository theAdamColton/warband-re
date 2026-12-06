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
    rglString &operator=(const rglString &s);
    void append(int const &value);
    void convert_to_lowercase();
    ~rglString();
    char data_[20];
};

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
extern double DXUtil_Timer(TIMER_COMMAND);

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

struct MBNetAddress
{
    char pad[0x10];
};

class Network_player
{
  public:
    void set_active_state(int state);
    void reset();
    void reset_bought_item_ids();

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
    int add_new_player(const unsigned int &id, const MBNetAddress &addr);
    void init_for_new_map();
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
    bool activate_player(const unsigned long long &id, const unsigned char *name, const int &name_len,
                         const int &player_idx, const int &mode, const long long &field_190,
                         const rglString &name_string, const unsigned int &field_f440, const int &field_f444,
                         unsigned long long *data, unsigned int field_f468, unsigned int field_f46c);
};

extern Multiplayer_data multiplayer_data;
extern unsigned long rgl_cur_msec[5];
extern unsigned int vc_rand_seed;
extern void *cur_mission;

// One packet still queued for sending; its rglString at +0x10 is destroyed on clear.
struct Packet_queue_entry
{
    char pad_0[0x10];
    rglString string;
    char pad_18[0xc8 - 0x10 - sizeof(rglString)];
};

// One group (troop class) of a team, 0x10c0 bytes. Only the fields the
// multiplayer team reset writes are named.
struct Group_orders
{
    char data[0x10c0];
};

static void init_team_groups(char *team, const int &team_no)
{
    *(int *)(team + 8) = team_no;
    std::vector<Group_orders> *groups = (std::vector<Group_orders> *)(team + 0x10);
    groups->clear();
    for (int i = 0; i < 9; i++)
    {
        Group_orders g;
        *(int *)(g.data + 0x00) = -1;
        *(int *)(g.data + 0x04) = 0;
        *(int *)(g.data + 0x08) = 0;
        *(int *)(g.data + 0x0c) = 3;
        *(int *)(g.data + 0x10) = 1;
        for (int t = 0; t < 4; t++)
        {
            *(int *)(g.data + 0x18 + t * 0x10) = 2;
            *(unsigned long *)(g.data + 0x20 + t * 0x10) = rgl_cur_msec[2];
        }
        *(int *)(g.data + 0x58) = 0;
        *(int *)(g.data + 0x5c) = -1;
        *(float *)(g.data + 0x60) = 20.0f;
        *(float *)(g.data + 0x64) = 20.0f;
        *(float *)(g.data + 0x68) = 20.0f;
        *(int *)(g.data + 0x70) = 0;
        *(int *)(g.data + 0x74) = 0;
        *(int *)(g.data + 0x78) = 0;
        *(int *)(g.data + 0x80) = 0;
        *(float *)(g.data + 0x88) = 0;
        *(float *)(g.data + 0x8c) = 0.001f;
        *(int *)(g.data + 0x90) = 0;
        *(int *)(g.data + 0x98) = 0;
        *(int *)(g.data + 0x9c) = 4;
        *(int *)(g.data + 0xa0) = 2;
        *(float *)(g.data + 0xa4) = 20.0f;
        *(float *)(g.data + 0xa8) = 20.0f;
        *(float *)(g.data + 0xac) = 20.0f;
        *(int *)(g.data + 0xb4) = -1;
        *(int *)(g.data + 0xb8) = 0;
        groups->push_back(g);
    }
}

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

// WBRE_EQUIV _ZN16Multiplayer_data15activate_playerERKyPKhRKiS5_S5_RKxRK9rglStringRKjS5_Pyjj: same [demoted seed=0x7e7f5195ee8c9048: run #240 (m8:0x3000f488=ptr): memory write differs at 0x3000f550: target=0000000000000000 vs ours=2900000029000000]
// mode gates, player-slot writes, string copies, RNG draws and two queue clears; GCC uses a different
// callee-saved set/prologue and the local team-reset helper's stack layout differs.
bool Multiplayer_data::activate_player(const unsigned long long &id, const unsigned char *name,
                                       const int &name_len, const int &player_idx, const int &mode,
                                       const long long &field_190, const rglString &name_string,
                                       const unsigned int &field_f440, const int &field_f444,
                                       unsigned long long *data, unsigned int field_f468,
                                       unsigned int field_f46c)
{
    if (mode == 1)
    {
        if (*(int *)((char *)this + 0xfc) <= *(int *)((char *)this + 0xf4))
            return false;
    }
    else if (mode == 2)
    {
        if (*(int *)((char *)this + 0x100) <= *(int *)((char *)this + 0xf4))
            return false;
    }
    else if (mode != 3)
        return false;

    char *base = (char *)this + (long long)player_idx * 0x103c8;
    Network_player *player = (Network_player *)(base + 0x158);
    *(unsigned long long *)(base + 0xfd10) = id;
    *(int *)(base + 0x10518) = name_len;
    for (int i = 0; i < name_len; i++)
        *(unsigned char *)(base + 0xfd18 + i) = name[i];

    player->set_active_state(2);
    double now = DXUtil_Timer(TIMER_GETAPPTIME);
    *(double *)(base + 0x170) = now;
    *(unsigned char *)(base + 0x178) = 0;
    *(int *)(base + 0xf308) = mode;
    *(long long *)(base + 0x190) = field_190;
    *(double *)(base + 0x198) = -1000.0;
    *(unsigned char *)(base + 0x1a0) = 0;

    rglString *string_1 = (rglString *)(base + 0xf310);
    *string_1 = name_string;
    rglString *string_2 = (rglString *)(base + 0xf3a8);
    *string_2 = *string_1;
    string_2->convert_to_lowercase();

    *(unsigned int *)(base + 0xf440) = field_f440;
    *(int *)(base + 0xf444) = field_f444;
    for (int i = 0; i < 4; i++)
        *(unsigned long long *)(base + 0xf448 + i * 8) = data[i];
    *(unsigned int *)(base + 0xf468) = field_f468;
    *(int *)(base + 0xf46c) = field_f46c;

    unsigned int r = vc_rand_seed * 0x343fd + 0x269ec3;
    vc_rand_seed = r;
    int value = (r >> 16) & 0x3ff;
    *(int *)(base + 0xf554) = value;
    *(int *)(base + 0xf550) = value;

    ((std::vector<Packet_queue_entry> *)(base + 0xf488))->clear();
    ((std::vector<Packet_queue_entry> *)(base + 0xf4a0))->clear();

    char *player_base = base + 0x158;
    *(void **)(player_base + 0xf320) = *(void **)(player_base + 0xf318);

    init_team_groups((char *)cur_mission + 8 + ((long long)player_idx + 0x537) * 0x20, player_idx);
    return true;
}

// WBRE_WIP _ZN16Multiplayer_data14add_new_playerERKjRK12MBNetAddress: fails fuzz --runs 1500 --seed 0x3c6ef372fe94f82a (run #441): stop mismatch: target=pages vs ours=ret; was EQUIV: two-pass slot search with identical
// reset/timer/set_active_state tails; only codegen differs (callee-saved set, loop-exit form pointer vs counter,
// maxss ordering, prologue scheduling).
int Multiplayer_data::add_new_player(const unsigned int &id, const MBNetAddress &addr)
{
    float best = -10000000.0f;
    char *slot = (char *)this + 0x158;
    for (int i = 0; i < 250; i++, slot += 0x103c8)
    {
        if (*(int *)slot != 0)
            continue;
        float t =
            (float)((long long)rgl_cur_msec[*(int *)(slot + 8)] - *(long long *)(slot + 0x10)) / 100000.0f;
        if (t >= 0.0f)
        {
            char *dst = (char *)this + (long long)i * 0x103c8;
            ((Network_player *)slot)->reset();
            double *stamp = (double *)(dst + 0xf628);
            *stamp = DXUtil_Timer(TIMER_GETAPPTIME);
            stamp[1] = DXUtil_Timer(TIMER_GETAPPTIME);
            ((Network_player *)slot)->set_active_state(1);
            *(char *)(dst + 0x178) = 0;
            *(unsigned int *)(dst + 0x1ac) = id;
            *(unsigned long long *)(dst + 0x1b0) = *(unsigned long long *)&addr;
            return i;
        }
        if (t > best)
            best = t;
    }
    float limit = best - 0.1f;
    slot = (char *)this + 0x158;
    for (int i = 0; i < 250; i++, slot += 0x103c8)
    {
        if (*(int *)slot != 0)
            continue;
        float t =
            (float)((long long)rgl_cur_msec[*(int *)(slot + 8)] - *(long long *)(slot + 0x10)) / 100000.0f;
        if (t < limit)
            continue;
        char *dst = (char *)this + (long long)i * 0x103c8;
        ((Network_player *)slot)->reset();
        double *stamp = (double *)(dst + 0xf628);
        *stamp = DXUtil_Timer(TIMER_GETAPPTIME);
        stamp[1] = DXUtil_Timer(TIMER_GETAPPTIME);
        ((Network_player *)slot)->set_active_state(1);
        *(char *)(dst + 0x178) = 0;
        *(unsigned int *)(dst + 0x1ac) = id;
        *(unsigned long long *)(dst + 0x1b0) = *(unsigned long long *)&addr;
        return i;
    }
    return -1;
}

// WBRE_EQUIV _ZN16Multiplayer_data16init_for_new_mapEv: per-slot field writes, packet-queue clear and tail copies
// verified instruction-for-instruction; remaining gap is codegen (loop-exit form pointer bound vs counter,
// prologue scheduling and store order around the slot advance).
void Multiplayer_data::init_for_new_map()
{
    char *slot = (char *)this;
    for (int count = 250; count != 0; count--, slot += 0x103c8)
    {
        *(unsigned short *)(slot + 0xf668) = 0;
        *(char *)(slot + 0xf4d9) = 0;
        *(char *)(slot + 0xf6b0) = 0;
        *(int *)(slot + 0xf4dc) = -1;
        *(char *)(slot + 0xf4e0) = 0;
        *(int *)(slot + 0xf4e4) = 2;
        *(int *)(slot + 0xf4e8) = -1;
        *(int *)(slot + 0xf4ec) = 0;
        *(int *)(slot + 0xf4f0) = 0;
        *(int *)(slot + 0xf4f4) = 0;
        *(unsigned short *)(slot + 0xf66a) = 0;
        *(unsigned short *)(slot + 0xf66c) = 0;
        *(int *)(slot + 0xf640) = 0;
        *(int *)(slot + 0xf644) = 0;
        *(int *)(slot + 0xf648) = 0;
        *(int *)(slot + 0xf650) = 0;
        *(int *)(slot + 0xf654) = 0;
        *(int *)(slot + 0xf658) = 0;
        ((Network_player *)(slot + 0x158))->reset_bought_item_ids();

        // Detach the queued packets (one entry per 0xc8 bytes, string at +0x10).
        unsigned long long begin = *(unsigned long long *)(slot + 0xf488);
        unsigned long long finish = *(unsigned long long *)(slot + 0xf490);
        *(unsigned long long *)(slot + 0xf550) = *(unsigned long long *)(slot + 0xf548);
        *(unsigned long long *)(slot + 0xf478) = *(unsigned long long *)(slot + 0xf470);
        for (Packet_queue_entry *e = (Packet_queue_entry *)begin; e != (Packet_queue_entry *)finish; e++)
            ((rglString *)((char *)e + 0x10))->~rglString();
        *(unsigned long long *)(slot + 0xf490) = begin;
        *(unsigned long long *)(slot + 0xf478) = *(unsigned long long *)(slot + 0xf470);
    }

    unsigned long long *server_tables = (unsigned long long *)((char *)&multiplayer_data + 0xfdb300);
    server_tables[1] = server_tables[0];
    unsigned long long *client_tables = (unsigned long long *)((char *)&multiplayer_data + 0xfdb330);
    client_tables[1] = client_tables[0];
    for (int i = 0; i < 4; i++)
    {
        int *group = (int *)((char *)this + 0x104 + i * 0x14);
        group[4] = -1;
        group[0] = 0;
        group[1] = 0;
        group[2] = 0;
        group[3] = 0;
    }
    *(char *)((char *)this + 0xfdb2d0) = 0;
    *(int *)((char *)this + 0x114) = *(int *)((char *)this + 0xfdb2c8);
    *(int *)((char *)this + 0x128) = *(int *)((char *)this + 0xfdb2cc);
    *(int *)((char *)this + 0xfdb2a8) = *(int *)((char *)this + 0xfdb2bc);
    *(int *)((char *)this + 0xfdb2ac) = *(int *)((char *)this + 0xfdb2c0);
    *(int *)((char *)this + 0xfdb2b8) = *(int *)((char *)this + 0xfdb2c4);
}
