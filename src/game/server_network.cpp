// Server_network (multiplayer server).

#include "../../include/basic_game.h"
#define WBRE_NO_MISSION_DELETE_OBJECT_DEF
#include "../../include/language_manager.h"
#include "../../include/mission.h"
#include "../../include/mission_template.h"
#include "../../include/rgl_math.h"
#include <cstring>
#include <vector>

// One queued control packet's worth of inputs; the fields the server reads
// back out of it after receive_client_actions.
class Server_control_rec
{
  public:
    float look_dirf;             // 0x00
    float look_dir_x;            // 0x04
    float look_dir_y;            // 0x08
    float look_dir_z;            // 0x0c
    char pad_10[4];              // 0x10 left uninitialised
    int field_14;                // 0x14
    int agent_flags_hi;          // 0x1c
    unsigned int agent_flags_lo; // 0x20
};

class MPL_event
{
  public:
    MPL_event();
    long long pad[0x228 / 8];
};

// One queued packet: the acknowledged sent-packet id plus the table entries it
// confirmed, followed by the pending scripting events it acknowledges.
struct Packet_table_entry
{
    int index_a; // selects Network_player::queue
    int index_b; // indexes that queue
    int data[4]; // copied into the server table when index_b hits the row start
};

struct Packet_contents_rec
{
    unsigned int id;           // 0x000 packet id
    char pad_4[4];             // 0x004
    double timestamp;          // 0x008
    int num_ack_ids;           // 0x010
    int num_table_entries;     // 0x014
    unsigned int ack_ids[250]; // 0x018
    // table entries start at 0x400
};

// One 20-byte row of the server table updated by confirmed packets.
struct Server_table_entry
{
    int data[5];
};

// One queued outgoing packet; +0x004 holds the highest sent-packet id that
// the client has confirmed for it. 0xc8 bytes: the target indexes rows with a
// 200-byte stride (25 qwords).
struct Packet_queue_entry
{
    char pad_0[4];
    unsigned int field_4; // 0x004 highest confirmed sent-packet id
    char pad_8[0xc8 - 0x8];
};

class Network_player
{
  public:
    void add_event_to_send(const MPL_event &e);

    void reset();

    int status;                                         // 0x00000 (2 = active)
    char pad_4[0x14 - 0x4];                             // 0x00004
    int troop_no;                                       // 0x00014
    char pad_18[0x20 - 0x18];                           // 0x00018
    bool disconnecting;                                 // 0x00020
    char pad_21[0xf1b8 - 0x21];                         // 0x00021
    rglString name;                                     // 0xf1b8 the player's displayed name
    char pad_f250[0xf318 - 0xf250];                     // 0xf250
    std::vector<Server_table_entry> server_table;       // 0x0f318
    std::vector<Packet_queue_entry> queue[2];           // 0x0f330
    char pad_f360[0xf384 - 0xf360];                     // 0x0f360
    int agent_no;                                       // 0x0f384
    bool field_f388;                                    // 0x0f388
    char pad_f389[0xf38c - 0xf389];                     // 0x0f389
    int team_no;                                        // 0x0f38c
    char pad_f390[0xf398 - 0xf390];                     // 0x0f390
    int team_chat_state;                                // 0x0f398
    char pad_f39c[0xf3a0 - 0xf39c];                     // 0x0f39c
    char field_f3a0;                                    // 0x0f3a0
    char pad_f3a1[0xf408 - 0xf3a1];                     // 0x0f3a1
    std::vector<MPL_event> events;                      // 0x0f408 queued for sending
    char pad_f420[0xf440 - 0xf420];                     // 0x0f420
    std::vector<Packet_contents_rec *> resent_packets;  // 0x0f440
    std::vector<Packet_contents_rec *> unacked_packets; // 0x0f458
    char pad_f470[0xf4e8 - 0xf470];                     // 0x0f470
    rglVec3 position;                                   // 0x0f4e8
    char pad_f4f8[0xf510 - 0xf4f8];                     // 0x0f4f8
    short field_f510;                                   // 0x0f510
    char pad_f512[0xf516 - 0xf512];                     // 0x0f512
    unsigned short field_f516;                          // 0x0f516
    char pad_f518[0xf56c - 0xf518];                     // 0x0f518
    int resent_packet_count;                            // 0x0f56c
    char pad_f570[0x103c8 - 0xf570];                    // 0x0f570
};

class Network_manager
{
  public:
    void get_server_settings_event(MPL_event &e, int const &a, int const &b, int const &c);
    void get_notify_change_troop_event(MPL_event &e, int const &a, int const &b);
    void get_notify_change_team_event(MPL_event &e, int const &a, int const &b);
    void get_player_quit_event(MPL_event &e, int const &param);
    void get_item_use_approve_event(MPL_event &e, int const &param);
    void get_send_message_team_server_event(MPL_event &e, int const &a, rglString const &s);
    void get_send_message_all_server_event(MPL_event &e, int const &a, rglString const &s);
    void ensure_server_table_size(int const &a, int const &b);

    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
    int f18;
    int f1c;
    int f20;
    int f24;
    int f28;
    int f2c;
    int f30;
    int f34;
    char pad_38[0x60 - 0x38];
    rglCritical_section crit_; // 0x60
    char pad_90[0x110 - 0x98];
    std::vector<int> ban_player_nos; // 0x110
    std::vector<float> ban_times;    // 0x128
};
extern Network_manager network_manager;

extern std::vector<long long> ban_player_ids;
extern std::vector<bool> ban_player_bits;
extern unsigned long rgl_cur_msec[5];

struct Server_data_cell
{
    int f00;
    int f04;
    int f08;
    int f0c;
    int f10;
    int f14;
    char pad_18[4];
    int f1c;
    int f20;
    int f24;
    char pad_28[4];
    int f2c;
};

struct Multiplayer_data
{
    char pad_0[0xf0];            // 0x000
    int local_player_no;         // 0x0f0
    char pad_f4[0x158 - 0xf4];   // 0x0f4
    Network_player players[250]; // 0x158
    char pad_tail[0xfdb2d8 - 0xfdb2a8];
    int item_use_field; // 0xfdb2d8
    char pad_fdb2dc[0xfdb2f0 - 0xfdb2dc];
    int item_use_timer_type; // 0xfdb2f0
    char pad_fdb2f4[4];
    unsigned long item_use_msec;                     // 0xfdb2f8
    std::vector<Server_data_cell> server_tables_[2]; // 0xfdb300
    char pad_fdb330[0xfdb5c0 - 0xfdb330];
    int game_state_counter; // 0xfdb5c0
};
extern Multiplayer_data multiplayer_data;
extern Network_player network_players[251];

extern void item_use_action(const int &x);
extern "C" int mbnet_protocol_receive_incoming_commands(void *host, bool *flag);
class Network_buffer;

class Server_network
{
  public:
    Server_network();
    void reset();
    void add_auth_code(const int &code);
    bool is_auth_code_valid(const int &code);
    bool check_map_info_validity(const unsigned long long &map_crc, const unsigned long long &map_crc2,
                                 const unsigned int &a, const int &b, const int &c, const int &d);
    void add_player_to_ban_list(const unsigned long long &player_id, const int &player_no,
                                const rglString &reason, const bool &permanent, const int &duration);
    void broadcast_event_to_players_on_map(const MPL_event &event);
    void broadcast_event_to_players_on_map_with_distance(const MPL_event &event, rglMatrix_frame frame,
                                                         const float &distance);
    rglVec3 get_player_position(const int &player_no) const;
    void broadcast_event_to_players_on_map_except_player(const MPL_event &event, const int &except);
    void broadcast_event_to_all_players(const MPL_event &event);
    float get_network_player_priority_multiplier(const int &a, const int &b) const;
    float get_agent_priority_multiplier(const int &agent_no, const int &player_no) const;
    void process_viewing_presentation_event(const int &player_idx, const unsigned int &value);
    void item_use_approved(const int &param);
    bool can_view_team_message(const int &sender, const int &receiver);
    void process_send_message_team_event(const int &sender_no, const rglString &message);
    void process_send_message_all_event(const int &sender_no, const rglString &message);
    bool can_view_message(const int &sender, const int &receiver);
    void process_server_settings_change_event(const int &a, const int &b, const int &c);
    void process_troop_change_event(const int &a, const int &b);
    void process_team_change_event(const int &a, const int &b);
    void force_kill_player_agent(Network_player &p);
    void handle_packet_losses();
    void process_drop_item_event(const int &param);
    void disconnect_player_immediate(const int &player_no);
    void reset_table_data_to_default(const int &a, const int &b);
    void process_start_stop_using_item_event(const int &agent_no, const int &instance_no, const int &stop);
    void update_server_game_state(const rglStable_vector<Agent> &agents, const Network_player *player);
    void update_server_confirmed_sent_data(Network_player &player, const unsigned int *ids, const int &count);
    void process_pick_up_item_event(const int &agent_no, const int &instance_no);
    void server_consume_inputs_from_multiplayer();
    void receive_client_actions(Network_buffer &buffer, Control_rec &control, const int &player_no);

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

// The server keeps two map-info slots in anonymous .bss words (the binary is
// ET_EXEC, so address them directly): the primary slot (0x40f30c8) holds the
// scene index, a word and the map type id; the flag at 0x40f30f0 selects the
// alternative slot (0x40f30dc) a client can download into, which carries the
// scene index, two words and the two faction ids. A client's map-info packet
// (map_crc, map_crc2 and the four words) is valid when it matches the
// selected slot.
// WBRE_EQUIV _ZN14Server_network23check_map_info_validityERKyS1_RKjRKiS5_S5_: GCC 5.4 codegen
//   only: the target reaches the anonymous map-info words rip-relative, ours with absolute
//   addressing (ET_EXEC, so runtime-equivalent); the target keeps the param_2/param_3 pointers
//   in r13/r14 and spills the param_1 value, ours keeps the param_1 pointer in r14 and spills
//   the parameter pointers; the target re-derives the site pointer inside each compare block,
//   ours reuses rbp; the final &&-chain compiles to sete al there vs a jne chain + mov eax,1
//   here. Same slot selection, checksum computation (identical inlined get_file_string +
//   StringCrc32), load_scene_objects(0, false) temporaries, compare order and return value.
bool Server_network::check_map_info_validity(const unsigned long long &map_crc,
                                             const unsigned long long &map_crc2, const unsigned int &a,
                                             const int &b, const int &c, const int &d)
{
    Site *site;
    if (*(char *)0x40f30f0)
    {
        site = &cur_game->sites[*(int *)0x40f30dc];
        if (!site->scene_checksum)
        {
            rglString s = site->get_file_string();
            CCrc32Static::StringCrc32(s.char_p(), *reinterpret_cast<unsigned int *>(&site->scene_checksum));
        }
        if (site->scene_checksum != map_crc)
            return false;
        if (!site->scene_objects_loaded)
            site->load_scene_objects(0, false);
        if (map_crc2 != *(unsigned long long *)((char *)site + 0x20))
            return false;
        return a == *(int *)0x40f30e0 && b == *(int *)0x40f30e4 && c == *(int *)0x40f30e8 &&
               d == *(int *)0x40f30ec;
    }
    site = &cur_game->sites[*(int *)0x40f30c8];
    if (!site->scene_checksum)
    {
        rglString s = site->get_file_string();
        CCrc32Static::StringCrc32(s.char_p(), *reinterpret_cast<unsigned int *>(&site->scene_checksum));
    }
    if (site->scene_checksum != map_crc)
        return false;
    if (!site->scene_objects_loaded)
        site->load_scene_objects(0, false);
    if (map_crc2 != *(unsigned long long *)((char *)site + 0x20))
        return false;
    return a == *(int *)0x40f30cc && b == *(int *)0x40f30d8 &&
           c == *(int *)((char *)&multiplayer_data + 0x114) &&
           d == *(int *)((char *)&multiplayer_data + 0x128);
}

void Server_network::add_player_to_ban_list(const unsigned long long &player_id, const int &player_no,
                                            const rglString &reason, const bool &permanent,
                                            const int &duration)
{
    (void)reason;
    (void)permanent;
    (void)duration;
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
        ban_player_ids.push_back(player_id);
        ban_player_bits.push_back(true);
    }
    network_manager.ban_player_nos.push_back(player_no);
    network_manager.ban_times.push_back((float)(long long)rgl_cur_msec[0] / 100000.0f + 3600.0f);
}

// WBRE_EQUIV _ZN14Server_network23process_drop_item_eventERKi: same guards, double get_wielded_item
// probe, drop_item(slot,-1), weapon refresh and player head block; only codegen differs (early-exit
// epilogue block placement, cur_mission reload into rcx vs rbx reuse, show/hide branch polarity).
void Server_network::process_drop_item_event(const int &param)
{
    if (param < 0 || param >= cur_mission->agents.num_allocated)
        return;
    Agent &agent = cur_mission->agents[param];
    if (!*(int *)((char *)&agent + 0x08) || *(int *)((char *)&agent + 0x34) != 1 ||
        *(int *)((char *)&agent + 0x2c) != 0)
        return;
    if (agent.get_wielded_item(0) >= 0)
    {
        agent.drop_item(agent.get_wielded_item(0), -1);
        agent.refresh_meshes_and_encumbrance();
        agent.update_weapons();
        int player_agent_no = cur_mission->player_agent_no;
        if (param == player_agent_no && player_agent_no >= 0)
        {
            cur_mission->agents[cur_mission->player_agent_no].update_weapon_meshes();
            if (cur_game->field_14174 != 0)
                cur_mission->agents[cur_mission->player_agent_no].hide_head();
            else
                cur_mission->agents[cur_mission->player_agent_no].show_head();
        }
    }
    else if (agent.get_wielded_item(1) >= 0)
    {
        agent.drop_item(agent.get_wielded_item(1), -1);
        agent.refresh_meshes_and_encumbrance();
        agent.update_weapons();
        int player_agent_no = cur_mission->player_agent_no;
        if (param == player_agent_no && player_agent_no >= 0)
        {
            cur_mission->agents[cur_mission->player_agent_no].update_weapon_meshes();
            if (cur_game->field_14174 != 0)
                cur_mission->agents[cur_mission->player_agent_no].hide_head();
            else
                cur_mission->agents[cur_mission->player_agent_no].show_head();
        }
    }
}

// Starting a scene-prop use from the local player also schedules its network
// approval delay on the global timer.
void server_begin_player_item_use(int const &instance_no)
{
    Agent *agent = &cur_mission->agents[cur_mission->player_agent_no];
    unsigned long long mask = 0xff0000000ULL;
    agent->set_currently_being_used_item_id(instance_no);
    float speed = *(float *)((char *)agent + 0x91fc);
    Mob_kind *kinds = mob_kinds;
    int kind_no =
        *(int *)((char *)&cur_mission->mission_objects[agent->get_currently_being_used_item_id()] + 0x1b8);
    float use_time =
        (float)((*(unsigned long long *)((char *)&kinds[kind_no] + 0x98) & mask) >> 0x1c) / speed;
    if (use_time > 0.0f)
    {
        speed = *(float *)((char *)agent + 0x91fc);
        Mob_kind *used_kinds = mob_kinds;
        int used = agent->get_currently_being_used_item_id();
        int used_kind = *(int *)((char *)&cur_mission->mission_objects[used] + 0x1b8);
        unsigned long long use_value =
            (*(unsigned long long *)((char *)&used_kinds[used_kind] + 0x98) & mask) >> 0x1c;
        unsigned long now = rgl_cur_msec[multiplayer_data.item_use_timer_type];
        multiplayer_data.item_use_field = 0;
        now -= (long)(int)(-((float)use_value / speed) * 100000.0f);
        multiplayer_data.item_use_msec = now;
    }
    *(char *)((char *)cur_game + 0x768) = 0;
}

// WBRE_EQUIV _ZN14Server_network35process_start_stop_using_item_eventERKiS1_S1_: identical validation,
// trigger search, agent/item checks, timer math and approval event; GCC lays the two agent scans and
// the helper call out with a different register allocation and frame size (933 vs 1084 bytes).
void Server_network::process_start_stop_using_item_event(const int &agent_no, const int &instance_no,
                                                         const int &stop)
{
    if (instance_no < 0 || instance_no >= cur_mission->mission_objects.num_allocated)
        return;
    Mission_object &object = cur_mission->mission_objects[instance_no];
    if (!*(int *)((char *)&object + 0x08))
        return;
    if (agent_no < 0 || agent_no >= cur_mission->agents.num_allocated)
        return;
    Agent &agent = cur_mission->agents[agent_no];
    if (!*(int *)((char *)&agent + 0x08))
        return;

    Mob_kind &kind = mob_kinds[*(int *)((char *)&object + 0x1b8)];
    bool found = false;
    for (int i = 0; i < kind.triggers.num_triggers; i++)
    {
        Simple_trigger &trigger = kind.triggers.triggers[i];
        float interval = trigger.interval;
        float floor_value = floorf(interval);
        int event_no = (int)floor_value;
        if (interval - floor_value > 0.5f)
            event_no++;
        if (event_no == -0x2c)
        {
            found = true;
            break;
        }
    }
    if (!found)
        return;

    if (*(int *)((char *)&agent + 0x34) != 1 || *(int *)((char *)&agent + 0x2c) != 0)
        return;

    if (stop)
    {
        int none = -1;
        *(unsigned long *)((char *)&agent + 0x1c8) = rgl_cur_msec[*(int *)((char *)&agent + 0x1c0)];
        agent.set_currently_being_used_item_id(none);
        return;
    }

    float elapsed = (float)(long)(rgl_cur_msec[*(int *)((char *)&object + 0x1a0)] -
                                  *(unsigned long *)((char *)&object + 0x1a8)) /
                    100000.0f;
    if (elapsed < 0.0f)
        return;
    if (!agent.can_use_item(instance_no))
        return;

    for (int i = 0; i < cur_mission->agents.num; i++)
    {
        Agent &other = cur_mission->agents[i];
        if (*(int *)((char *)&other + 0x08) && other.get_currently_being_used_item_id() == instance_no)
            return;
    }

    int kind_no = *(int *)((char *)&cur_mission->mission_objects[instance_no] + 0x1b8);
    unsigned long long use_value =
        (*(unsigned long long *)((char *)&mob_kinds[kind_no] + 0x98) & 0xff0000000ULL) >> 0x1c;
    float use_time = (float)use_value / *(float *)((char *)&agent + 0x91fc);
    *(unsigned long *)((char *)&agent + 0x1c8) =
        rgl_cur_msec[*(int *)((char *)&agent + 0x1c0)] - (long)(int)(-use_time * 100000.0f);
    agent.set_currently_being_used_item_id(instance_no);

    if (cur_mission->player_agent_no == agent_no)
    {
        if (*(char *)((char *)cur_game + 0x768) == 0)
            return;
        server_begin_player_item_use(instance_no);
        return;
    }

    if (basic_game.mode == 0)
        return;
    MPL_event event;
    network_manager.get_item_use_approve_event(event, instance_no);
    Agent &a = cur_mission->agents[agent_no];
    multiplayer_data.players[*(int *)((char *)&a + 0x3c)].add_event_to_send(event);
}

static inline float disconnect_trigger_elapsed(int timer_type, unsigned long msec)
{
    return (float)(long long)(rgl_cur_msec[timer_type] - msec) / 100000.0f;
}

// WBRE_EQUIV _ZN14Server_network27disconnect_player_immediateERKi: fails fuzz --runs 1500 --seed 0x3c6ef372fe94f82a (run #561): written pages differ: target_only=['0x616c06da7000'; was EQUIV: identical active/disconnect paths, inline -0x1d trigger pass and reset/broadcast/table resets; frame layout and trigger block scheduling differ (863 vs 853 bytes)
void Server_network::disconnect_player_immediate(const int &player_no)
{
    Network_player &p = multiplayer_data.players[player_no];
    if (p.status == 2)
    {
        if (cur_mission)
        {
            Mission_template &mt = mission_templates[cur_mission->mission_template_no];
            basic_game.trigger_params[0] = player_no;
            for (int i = 0; i < mt.num_triggers; i++)
            {
                Mission_trigger &t = mt.triggers[i];
                if (t.status == 2)
                {
                    if (disconnect_trigger_elapsed(t.rearm_timer_type, t.rearm_msec) >= t.rearm_interval)
                    {
                        t.status = 0;
                        t.check_msec = rgl_cur_msec[t.check_timer_type];
                    }
                    else
                        continue;
                }
                if (t.status == 0)
                {
                    float v = t.check_interval;
                    if (!(-0.1f >= v))
                        continue;
                    float f = floorf(v);
                    int id = (int)f + 1;
                    if (v - f <= 0.5f)
                        id = (int)f;
                    if (id != -0x1d)
                        continue;
                    if (t.conditions.run(id))
                    {
                        t.status = 2;
                        t.rearm_msec = rgl_cur_msec[t.rearm_timer_type];
                        t.consequences.run(id);
                        continue;
                    }
                }
                if (t.status == 1 && disconnect_trigger_elapsed(t.delay_timer_type, t.delay_msec) >= t.delay)
                {
                    t.status = 2;
                    t.rearm_msec = rgl_cur_msec[t.rearm_timer_type];
                    t.consequences.run(-0x1d);
                }
            }
        }
        Server_network *self = (Server_network *)((char *)&network_manager + 0xf0);
        self->force_kill_player_agent(p);
        p.agent_no = -1;
        p.field_f388 = false;
        p.reset();
        *(unsigned long *)((char *)&p + 0x10) = rgl_cur_msec[*(int *)((char *)&p + 8)] + 18000000;
        MPL_event event;
        network_manager.get_player_quit_event(event, player_no);
        for (Network_player *q = multiplayer_data.players + 1; q != multiplayer_data.players + 250; q++)
            q->add_event_to_send(event);
        int a = 1;
        int b = player_no * 2;
        self->reset_table_data_to_default(a, b);
        b = player_no * 2 + 1;
        self->reset_table_data_to_default(a, b);
    }
    else
    {
        p.reset();
        *(unsigned long *)((char *)&p + 0x10) = rgl_cur_msec[*(int *)((char *)&p + 8)] + 5000000;
    }
}

static inline void set_server_value(Server_data_cell &cell, int value, int stamp)
{
    if (cell.f00 != value)
    {
        cell.f00 = value;
        cell.f2c = stamp;
    }
}

static inline void set_server_value_f08(Server_data_cell &cell, int value, int stamp)
{
    if (cell.f08 != value)
    {
        cell.f08 = value;
        cell.f2c = stamp;
    }
}

// WBRE_EQUIV _ZN14Server_network24update_server_game_stateERK16rglStable_vectorI5AgentEPK14Network_player: identical table writes, width-gated alt stance and 250-player two-slot update; register allocation and loop tails differ (1035 vs 1099 bytes)
void Server_network::update_server_game_state(const rglStable_vector<Agent> &agents,
                                              const Network_player *player)
{
    multiplayer_data.game_state_counter++;
    int start = 0;
    int count = agents.num * basic_game.server_table_widths[0];
    network_manager.ensure_server_table_size(start, count);

    int row_offset = 0;
    for (int i = 0; i < agents.num; i++)
    {
        if (agents.is_valid(i))
        {
            const Agent &agent = agents[i];
            int stamp = multiplayer_data.game_state_counter;
            Server_data_cell *row = &multiplayer_data.server_tables_[0][row_offset + 3];
            set_server_value(row[0], *(int *)((char *)&agent + 0x308), stamp);
            set_server_value(row[5], agent.get_wielded_item(0), stamp);
            set_server_value(row[6], agent.get_wielded_item(1), stamp);
            set_server_value(row[7], *(int *)((char *)&agent + 0x9260), stamp);
            set_server_value(row[8], *(int *)((char *)&agent + 0x9264), stamp);
            set_server_value(row[9], *(int *)((char *)&agent + 0x925c), stamp);
            set_server_value(row[10], *(int *)((char *)&agent + 0x92ac), stamp);
            set_server_value(row[11], *(int *)((char *)&agent + 0x9a8), stamp);
            set_server_value(row[12], *(int *)((char *)&agent + 0x9b0), stamp);
            set_server_value(row[13], *(int *)((char *)&agent + 0x9b8), stamp);
            set_server_value(row[14], *(int *)((char *)&agent + 0x9c0), stamp);
            set_server_value(row[15], *(int *)((char *)&agent + 0x9a4), stamp);
            set_server_value(row[16], *(int *)((char *)&agent + 0x9ac), stamp);
            set_server_value(row[17], *(int *)((char *)&agent + 0x9b4), stamp);
            set_server_value(row[18], *(int *)((char *)&agent + 0x9bc), stamp);
            set_server_value(row[19], *(int *)((char *)&agent + 0xa14), stamp);
            set_server_value(row[20], *(int *)((char *)&agent + 0xa18), stamp);
            set_server_value(row[21], *(int *)((char *)&agent + 0xa1c), stamp);
            set_server_value(row[22], *(int *)((char *)&agent + 0xa20), stamp);
            set_server_value(row[23], *(int *)((char *)&agent + 0x368), stamp);
            set_server_value(row[24], *(int *)((char *)&agent + 0x984), stamp);
            if (basic_game.server_table_widths[0] > 0x1c)
                set_server_value(row[25], *(unsigned char *)((char *)&agent + 0x138), stamp);
        }
        row_offset += basic_game.server_table_widths[0];
    }

    int one = 1;
    int table_size = 500;
    network_manager.ensure_server_table_size(one, table_size);

    Server_data_cell *cells = &multiplayer_data.server_tables_[1][0];
    for (int i = 0; i < 250; i++)
    {
        const Network_player &p = player[i];
        int stamp = multiplayer_data.game_state_counter;
        set_server_value(cells[0], p.field_f510, stamp);
        set_server_value_f08(cells[1], p.field_f516, stamp);
        cells += 2;
    }
}

// The client confirmed the given sent-packet ids: merge the id list against
// the player's unacked packets; for each confirmed packet apply its table
// entries to the player queues, drop the events it acknowledged, then move
// the packet onto the resent list.
// WBRE_EQUIV _ZN14Server_network33update_server_confirmed_sent_dataER14Network_playerPKjRKi: identical merge scan, span guards, queue-cell max store (cmov form), entry loop with cached rec id/table base/width, event search/erase (inverse-product counts, per-iteration reloads of the events vector and the unacked slot) and memmove-erase/push_back; codegen differs (frame layout, entry-loop bound rotation, 16-byte table copy as movdqu/movups vs 2x8B, register allocation and scheduling; 897 vs 797 bytes; under garbage fuzz states the event-scan bound can be astronomically large and both sides spin, but the original's 10-instruction scan loop trips the fuzzer's per-segment step cap before the 7-instruction one finishes — verified identical with a raised cap)
void Server_network::update_server_confirmed_sent_data(Network_player &player, const unsigned int *ids,
                                                       const int &count)
{
    int id_pos = 0;
    int packet_pos = 0;
    while (id_pos < count)
    {
        std::vector<Packet_contents_rec *> &unacked = player.unacked_packets;
        Packet_contents_rec **ubegin = *(Packet_contents_rec ***)&unacked;
        Packet_contents_rec **uend = *(Packet_contents_rec ***)((char *)&unacked + 8);
        if ((unsigned)packet_pos >= (unsigned)(unsigned int)(((char *)uend - (char *)ubegin) >> 3))
            break;
        Packet_contents_rec **slot = ubegin + packet_pos;
        Packet_contents_rec *rec = *slot;
        // The target loads the packet id once (edi) and reuses the cached
        // value for the merge scan and every queue-cell max store.
        unsigned int rec_id = rec->id;
        if ((unsigned)ids[id_pos] < rec_id)
        {
            ++id_pos;
            continue;
        }
        if (rec_id < (unsigned)ids[id_pos])
        {
            ++packet_pos;
            continue;
        }
        // Apply the packet's server-table entries to the player's queues. The
        // original guards on the raw byte spans of the queue and table (its
        // zero tests are the >>3/>>2 spans, not element counts).
        char *qbegin = *(char **)&player.queue[0];
        char *qend = *(char **)((char *)&player.queue[0] + 8);
        char *tbegin = *(char **)&player.server_table;
        char *tend = *(char **)((char *)&player.server_table + 8);
        if (((qend - qbegin) >> 3) != 0 && ((tend - tbegin) >> 2) != 0)
        {
            int num = rec->num_table_entries;
            if (num > 0)
            {
                Packet_table_entry *entries = (Packet_table_entry *)((char *)rec + 0x400);
                // The target caches the table base (r13) and the table width
                // (r10d) across the whole entry loop.
                Server_table_entry *table = (Server_table_entry *)tbegin;
                int width = basic_game.server_table_widths[0];
                for (int k = 0; k < num; ++k)
                {
                    Packet_table_entry &entry = entries[k];
                    Packet_queue_entry &cell = player.queue[entry.index_a][entry.index_b];
                    unsigned int m = cell.field_4;
                    if (m < rec_id)
                        m = rec_id;
                    cell.field_4 = m;
                    if (entry.index_b % width == 0)
                    {
                        int row = entry.index_b / width;
                        memcpy(&table[row], entry.data, 16);
                    }
                }
            }
        }
        // Drop the events this packet acknowledged. The event counts are the
        // target's modular-inverse products of the byte spans, not divisions;
        // the unacked slot/rec are reloaded on every ack-loop tail and the
        // loop bound is re-read from the fresh rec (garbage writes can land
        // anywhere under fuzzing).
        Packet_contents_rec **erase_end;
        if (rec->num_ack_ids > 0)
        {
            int j = 0;
            while (true)
            {
                // The target reloads the events vector and the unacked slot on
                // every ack iteration; volatile reads keep GCC from hoisting
                // them out of the loop (in-loop writes can clobber them).
                char *ebegin = (char *)(*reinterpret_cast<char *volatile *>(&player.events));
                char *eend = (char *)(*reinterpret_cast<char *volatile *>((char *)&player.events + 8));
                long long n_events = (((long long)(eend - ebegin)) >> 3) * 0xf128cfc4a33f128dLL;
                if (n_events != 0)
                {
                    unsigned long long ack_id = rec->ack_ids[j];
                    MPL_event *p = (MPL_event *)ebegin;
                    MPL_event *hit = 0;
                    unsigned long long first_key = (unsigned long long)p->pad[0];
                    if (ack_id <= first_key)
                    {
                        if (ack_id == first_key)
                            hit = p;
                        else
                        {
                            for (long long m = 0; m != n_events - 1; ++m)
                            {
                                ++p;
                                unsigned long long key = (unsigned long long)p->pad[0];
                                if (ack_id > key)
                                    break;
                                if (ack_id == key)
                                {
                                    hit = p;
                                    break;
                                }
                            }
                        }
                    }
                    if (hit)
                    {
                        // Shift the successors left over the hit, then pop the
                        // last slot. The target keeps the iteration-cached end
                        // (r13) for the next-check and the count product, and
                        // reloads it only after the shift loop ran (+0x25e).
                        MPL_event *next = hit + 1;
                        char *efinish = eend;
                        if (next != (MPL_event *)efinish)
                        {
                            long long n_after =
                                (((long long)((char *)efinish - (char *)next)) >> 3) * 0xf128cfc4a33f128dLL;
                            if (n_after > 0)
                            {
                                char *limit = (char *)hit + (n_after + 1) * 0x228;
                                MPL_event *it = (MPL_event *)next;
                                do
                                {
                                    *(it - 1) = *it;
                                    ++it;
                                } while ((char *)it != limit);
                                efinish = *(char **)((char *)&player.events + 8);
                            }
                        }
                        *(char **)((char *)&player.events + 8) = efinish - 0x228;
                    }
                }
                ++j;
                ubegin =
                    (Packet_contents_rec **)(*reinterpret_cast<Packet_contents_rec *volatile *>(&unacked));
                slot = ubegin + packet_pos;
                rec = (Packet_contents_rec *)(*reinterpret_cast<Packet_contents_rec *volatile *>(slot));
                if (rec->num_ack_ids <= j)
                    break;
            }
            erase_end = *(Packet_contents_rec ***)((char *)&unacked + 8);
        }
        else
            erase_end = uend;
        // Remove the packet from the unacked list and move it to the resent list.
        {
            Packet_contents_rec **next = slot + 1;
            Packet_contents_rec **new_end;
            if (next != erase_end)
            {
                ptrdiff_t nbytes = (char *)erase_end - (char *)next;
                if ((unsigned long long)(nbytes >> 3) != 0)
                {
                    memmove(slot, next, nbytes);
                    erase_end = *(Packet_contents_rec ***)((char *)&unacked + 8);
                    new_end = (Packet_contents_rec **)((char *)slot + ((char *)erase_end - (char *)next));
                }
                else
                    new_end = (Packet_contents_rec **)((char *)slot + nbytes);
            }
            else
                new_end = slot;
            *((Packet_contents_rec ***)&unacked + 1) = new_end;
            player.resent_packets.push_back(rec);
        }
        ++id_pos;
    }
}

// WBRE_EQUIV _ZN14Server_network27reset_table_data_to_defaultERKiS1_: identical entry store, a==0 remainder switch (mapping verified against the 29-entry jump table at 0x141d7d0) and a==1 parity stores; block order/branch polarity inverted and jump table locally emitted vs the shared .rodata table (247 vs 262 bytes)
void Server_network::reset_table_data_to_default(const int &a, const int &b)
{
    multiplayer_data.server_tables_[a][b].f2c = 0;
    if (a == 0)
    {
        int r = b % basic_game.server_table_widths[0];
        if ((unsigned int)r <= 28)
        {
            Server_data_cell &cell = multiplayer_data.server_tables_[0][b];
            switch (r)
            {
            case 0:
                cell.f0c = 0;
                cell.f10 = 0;
                cell.f14 = 0;
                break;
            case 1:
                cell.f04 = 0;
                break;
            case 2:
                cell.f04 = 0;
                break;
            case 3:
                cell.f00 = 1;
                break;
            case 4:
                cell.f00 = -2;
                break;
            case 5:
                cell.f00 = -2;
                break;
            case 6:
                cell.f04 = 0;
                break;
            case 7:
                cell.f04 = 0;
                break;
            case 8:
                cell.f00 = -1;
                break;
            case 9:
                cell.f00 = -1;
                break;
            case 10:
                cell.f00 = 0;
                break;
            case 11:
                cell.f00 = 0;
                break;
            case 12:
                cell.f00 = 0;
                break;
            case 13:
                cell.f00 = 0;
                break;
            case 14:
                cell.f00 = 0;
                break;
            case 15:
                cell.f00 = 0;
                break;
            case 16:
                cell.f00 = 0;
                break;
            case 17:
                cell.f00 = 0;
                break;
            case 18:
                cell.f00 = -1;
                break;
            case 19:
                cell.f00 = -1;
                break;
            case 20:
                cell.f00 = -1;
                break;
            case 21:
                cell.f00 = -1;
                break;
            case 22:
                cell.f00 = 0;
                break;
            case 23:
                cell.f00 = 0;
                break;
            case 24:
                cell.f00 = 0;
                break;
            case 25:
                cell.f00 = 0;
                break;
            case 26:
                cell.f00 = 0;
                break;
            case 27:
                cell.f00 = -1;
                break;
            case 28:
                cell.f00 = 0;
                break;
            }
        }
    }
    else if (a == 1)
    {
        int t = (unsigned int)b >> 31;
        int r = ((b + t) & 1) - t;
        if (r == 0)
            multiplayer_data.server_tables_[1][b].f00 = 0;
        else if (r == 1)
            multiplayer_data.server_tables_[1][b].f08 = 0;
    }
}

void Server_network::broadcast_event_to_players_on_map(const MPL_event &event)
{
    for (Network_player *p = network_players; p != network_players + 249; p++)
        p->add_event_to_send(event);
}

// WBRE_EQUIV _ZN14Server_network47broadcast_event_to_players_on_map_with_distanceERK9MPL_event15rglMatrix_frameRKf: loop index spilled/reloaded instead of kept in ebx, pointer takes ebx instead of ebp (308 vs 310 bytes)
void Server_network::broadcast_event_to_players_on_map_with_distance(const MPL_event &event,
                                                                     rglMatrix_frame frame,
                                                                     const float &distance)
{
    float max_dist_sq = distance * distance;
    int i = 1;
    Network_player *p = multiplayer_data.players + 1;
    while (i != 250)
    {
        if (p->status == 2 && p->team_chat_state == 1)
        {
            rglVec3 pos = get_player_position(i);
            float dz = frame.o.z - pos.z;
            float dy = frame.o.y - pos.y;
            float dx = frame.o.x - pos.x;
            if (dx * dx + dy * dy + dz * dz <= max_dist_sq && multiplayer_data.local_player_no != i)
            {
                MPL_event unused_event;
                (void)unused_event;
                p->add_event_to_send(event);
            }
        }
        i++;
        p++;
    }
}

rglVec3 Server_network::get_player_position(const int &player_no) const
{
    Network_player &p = multiplayer_data.players[player_no];
    int agent_no = p.agent_no;
    if (agent_no >= 0 && agent_no < cur_mission->agents.num_allocated)
    {
        Agent &agent = cur_mission->agents[agent_no];
        if (*(int *)((char *)&agent + 0x08) != 0 && *(int *)((char *)&agent + 0x34) == 1)
            return *(rglVec3 *)((char *)&agent + 0x44);
    }
    return p.position;
}

// WBRE_EQUIV _ZN14Server_network23force_kill_player_agentER14Network_player: identical guards, byte store and become_dead args; only local layout/store order differs (arg ints split 0xc/0x10 + 0x1c..0x24 vs contiguous 0x14..0x24, vec3 stored before vs interleaved with the int inits)
void Server_network::force_kill_player_agent(Network_player &p)
{
    int agent_no = p.agent_no;
    if (agent_no < 0 || agent_no >= cur_mission->agents.num_allocated)
        return;
    Agent &agent = cur_mission->agents[agent_no];
    if (!*(int *)((char *)&agent + 0x08) || *(int *)((char *)&agent + 0x34) != 1)
        return;
    int arg_a = -1;
    unsigned int arg_b = 0;
    int arg_c = -10000;
    int arg_d = -10000;
    int arg_e = -10000;
    rglVec3 arg_vec;
    arg_vec.x = 0.0f;
    arg_vec.y = 0.0f;
    arg_vec.z = 0.0f;
    *(char *)((char *)&agent + 0x92b0) = 0;
    agent.become_dead(arg_a, arg_b, arg_c, arg_d, arg_e, -1, arg_vec, -1);
}

float Server_network::get_network_player_priority_multiplier(const int &a, const int &b) const
{
    return 1000.0f;
}

// WBRE_EQUIV _ZNK14Server_network29get_agent_priority_multiplierERKiS1_: identical logic; our early returns split the epilogue while the target keeps one result slot and a shared exit, changing instruction scheduling/register allocation
float Server_network::get_agent_priority_multiplier(const int &agent_no_ref, const int &player_no_ref) const
{
    int agent_no = agent_no_ref;
    if (agent_no < 0 || agent_no >= cur_mission->agents.num_allocated)
        return 10.0f;
    const Agent &agent = cur_mission->agents[agent_no];
    if (!agent.valid)
        return 10.0f;
    if (agent_no == cur_mission->player_agent_no)
        return 10000.0f;

    const Network_player &src = multiplayer_data.players[player_no_ref];
    int src_agent_no = src.agent_no;
    bool use_agent = src_agent_no >= 0 && src_agent_no < cur_mission->agents.num_allocated &&
                     cur_mission->agents[src_agent_no].valid;
    rglVec3 src_pos;
    rglVec3 src_dir;
    src_dir.x = 0.0f;
    src_dir.y = 0.0f;
    src_dir.z = 0.0f;
    if (use_agent)
    {
        const Agent &src_agent = cur_mission->agents[src_agent_no];
        src_pos = src_agent.position;
        src_dir = *(const rglVec3 *)((const char *)&src_agent + 0x9478);
    }
    else
    {
        src_pos = src.position;
    }

    float dx = agent.position.x - src_pos.x;
    float dy = agent.position.y - src_pos.y;
    float dz = agent.position.z - src_pos.z;
    float dist_sq = dy * dy + dx * dx + dz * dz;
    float dist = sqrtf(dist_sq);
    if (dist > 1.0e-10f)
    {
        float inv = 1.0f / dist;
        dx *= inv;
        dy *= inv;
        dz *= inv;
    }
    else
    {
        dx = 0.0f;
        dy = 1.0f;
        dz = 0.0f;
    }
    if (dist < 10.0f)
        return 1000.0f;
    float mult = 70.0f / (dist + 10.0f);
    mult *= mult;
    if (!use_agent)
        return mult;
    float dot = dx * src_dir.x + dy * src_dir.y + dz * src_dir.z;
    if (dot > 0.5f)
        return mult * (dot * 3.0f + 1.0f);
    if (dot < 0.0f)
        return mult * 0.2f;
    return mult;
}

void Server_network::process_viewing_presentation_event(const int &player_idx, const unsigned int &value)
{
    PCHAR(player_idx, 0x158 + 0xf558) = (value != 0);
}

void Server_network::item_use_approved(const int &param)
{
    if (*(char *)((char *)cur_game + 0x768) == 0)
        return;
    server_begin_player_item_use(param);
}

// Living players see team messages from living teammates only; dead players
// (and spectators) see them only from other players without a living agent.
// WBRE_EQUIV _ZN14Server_network21can_view_team_messageERKiS1_: receiver base add not sunk past the status test, rdi/rsi swapped, last valid-check branch inverted (316 vs 326 bytes)
bool Server_network::can_view_team_message(const int &sender, const int &receiver)
{
    Network_player &s = multiplayer_data.players[sender];
    if (cur_mission->agents.is_valid(s.agent_no) && cur_mission->agents[s.agent_no].is_alive())
    {
        Network_player &r = multiplayer_data.players[receiver];
        return r.status == 2 && r.team_chat_state == 1 && r.team_no == s.team_no &&
               cur_mission->team_relations[r.team_no][r.team_no] == 1;
    }
    Network_player &r = multiplayer_data.players[receiver];
    if (r.status == 2 && r.team_chat_state == 1 && r.team_no == s.team_no &&
        cur_mission->team_relations[r.team_no][r.team_no] == 1)
        return !(cur_mission->agents.is_valid(r.agent_no) && cur_mission->agents[r.agent_no].is_alive());
    return false;
}

// Builds "[*]<team label>* [<name>] <message>" for a team message, shows it
// in the sender's own killfeed when they may view it, and queues the server
// event for every other player who may view it (hosting servers only).
// WBRE_EQUIV _ZN14Server_network31process_send_message_team_eventERKiRK9rglString: label lookup branches on a found flag with a default not_found pointer (target appends unconditionally after the scan loop, no pointer-null test); remainder byte-identical to the EQUIV process_send_message_all_event except colour constant and team can_view/event callees; only codegen differs (temporaries in different stack slots, receiver loop rotated around the can_view call)
void Server_network::process_send_message_team_event(const int &sender_no, const rglString &message)
{
    rglString msg("");
    Network_player &sender_player = multiplayer_data.players[sender_no];
    if (sender_player.team_no == 2)
    {
        msg.append(rglString("*"));
        {
            rglString label("ui_capital_spec");
            int h = 0;
            for (int i = 0; i < label.get_length(); i++)
                h = (label[i] + h * 59) % 3571;
            std::vector<rglString> &bucket = language_manager.ids[h];
            const rglString *text = &language_manager.not_found;
            bool found = false;
            for (int i = 0; i < (int)bucket.size(); i++)
                if (bucket[i].same_as(label))
                {
                    text = &language_manager.texts[h][i];
                    found = true;
                    break;
                }
            if (!found)
            {
                language_manager.not_found = "STR NOT FOUND: ";
                language_manager.not_found.append(label);
            }
            msg.append(*text);
        }
        msg.append(rglString("* "));
    }
    else
    {
        int agent_no = sender_player.agent_no;
        bool has_living_agent = agent_no >= 0 && agent_no < cur_mission->agents.num_allocated;
        if (has_living_agent)
        {
            Agent &agent = cur_mission->agents[agent_no];
            has_living_agent = *(int *)((char *)&agent + 0x08) != 0 && *(int *)((char *)&agent + 0x34) == 1;
        }
        if (!has_living_agent)
        {
            msg.append(rglString("*"));
            {
                rglString label("ui_capital_dead");
                int h = 0;
                for (int i = 0; i < label.get_length(); i++)
                    h = (label[i] + h * 59) % 3571;
                std::vector<rglString> &bucket = language_manager.ids[h];
                const rglString *text = &language_manager.not_found;
                bool found = false;
                for (int i = 0; i < (int)bucket.size(); i++)
                    if (bucket[i].same_as(label))
                    {
                        text = &language_manager.texts[h][i];
                        found = true;
                        break;
                    }
                if (!found)
                {
                    language_manager.not_found = "STR NOT FOUND: ";
                    language_manager.not_found.append(label);
                }
                msg.append(*text);
            }
            msg.append(rglString("* "));
        }
    }
    msg.append(rglString("["));
    msg.append(sender_player.name);
    msg.append(rglString("] "));
    msg.append(message);
    if (can_view_team_message(sender_no, multiplayer_data.local_player_no) && sender_player.field_f3a0 == 0)
    {
        int color = (int)0xff8888cc;
        bool flag = true;
        rgl_window_manager.post_message_line(msg, color, flag);
    }
    if (basic_game.mode != 1)
    {
        MPL_event event;
        network_manager.get_send_message_team_server_event(event, sender_no, message);
        int receiver = 1;
        Network_player *q = multiplayer_data.players + 1;
        do
        {
            if (can_view_team_message(sender_no, receiver))
                q->add_event_to_send(event);
            receiver++;
            q++;
        } while (receiver != 250);
    }
}

// WBRE_EQUIV _ZN14Server_network30process_send_message_all_eventERKiRK9rglString: identical guards, inlined label lookups (hash/scan/STR NOT FOUND twice), appends, killfeed colour/flag and 1..249 receiver loop; only codegen differs (temporaries in different stack slots, receiver loop counter/spill layout, 1612 vs 1644 bytes)
void Server_network::process_send_message_all_event(const int &sender_no, const rglString &message)
{
    rglString msg("");
    Network_player &sender_player = multiplayer_data.players[sender_no];
    if (sender_player.team_no == 2)
    {
        msg.append(rglString("*"));
        {
            rglString label("ui_capital_spec");
            int h = 0;
            for (int i = 0; i < label.get_length(); i++)
                h = (label[i] + h * 59) % 3571;
            std::vector<rglString> &bucket = language_manager.ids[h];
            const rglString *found = 0;
            for (int i = 0; i < (int)bucket.size(); i++)
                if (bucket[i].same_as(label))
                {
                    found = &language_manager.texts[h][i];
                    break;
                }
            if (found)
                msg.append(*found);
            else
            {
                language_manager.not_found = "STR NOT FOUND: ";
                language_manager.not_found.append(label);
                msg.append(language_manager.not_found);
            }
        }
        msg.append(rglString("* "));
    }
    else if (!(cur_mission->agents.is_valid(sender_player.agent_no) &&
               cur_mission->agents[sender_player.agent_no].is_alive()))
    {
        msg.append(rglString("*"));
        {
            rglString label("ui_capital_dead");
            int h = 0;
            for (int i = 0; i < label.get_length(); i++)
                h = (label[i] + h * 59) % 3571;
            std::vector<rglString> &bucket = language_manager.ids[h];
            const rglString *found = 0;
            for (int i = 0; i < (int)bucket.size(); i++)
                if (bucket[i].same_as(label))
                {
                    found = &language_manager.texts[h][i];
                    break;
                }
            if (found)
                msg.append(*found);
            else
            {
                language_manager.not_found = "STR NOT FOUND: ";
                language_manager.not_found.append(label);
                msg.append(language_manager.not_found);
            }
        }
        msg.append(rglString("* "));
    }
    msg.append(rglString("["));
    msg.append(sender_player.name);
    msg.append(rglString("] "));
    msg.append(message);
    if (can_view_message(sender_no, multiplayer_data.local_player_no) && sender_player.field_f3a0 == 0)
    {
        int color = (int)0xffcccccc;
        bool flag = true;
        rgl_window_manager.post_message_line(msg, color, flag);
    }
    if (basic_game.mode != 1)
    {
        MPL_event event;
        network_manager.get_send_message_all_server_event(event, sender_no, message);
        int receiver = 1;
        Network_player *q = multiplayer_data.players + 1;
        do
        {
            if (can_view_message(sender_no, receiver))
                q->add_event_to_send(event);
            receiver++;
            q++;
        } while (receiver != 250);
    }
}

// WBRE_EQUIV _ZN14Server_network16can_view_messageERKiS1_: receiver base add hoisted (target addresses the alive-path fields directly), 218 vs 204 bytes
bool Server_network::can_view_message(const int &sender, const int &receiver)
{
    Network_player &s = multiplayer_data.players[sender];
    if (cur_mission->agents.is_valid(s.agent_no) && cur_mission->agents[s.agent_no].is_alive())
    {
        Network_player &r = multiplayer_data.players[receiver];
        return r.status == 2 && r.team_chat_state == 1;
    }
    Network_player &r = multiplayer_data.players[receiver];
    if (r.status == 2 && r.team_chat_state == 1)
        return !(cur_mission->agents.is_valid(r.agent_no) && cur_mission->agents[r.agent_no].is_alive());
    return false;
}

void Server_network::broadcast_event_to_players_on_map_except_player(const MPL_event &event,
                                                                     const int &except)
{
    for (int i = 1; i < 250; i++)
    {
        if (except != i)
            network_players[i].add_event_to_send(event);
    }
}

// Queue an event for every player slot but the server's own (0), skipping
// disconnecting players and, off a hosting server, inactive ones.
void Server_network::broadcast_event_to_all_players(const MPL_event &event)
{
    for (int i = 1; i < 250; i++)
    {
        Network_player &p = multiplayer_data.players[i];
        if (!p.disconnecting && (basic_game.mode == 1 || p.status != 0))
            p.events.push_back(event);
    }
}

// WBRE_EQUIV _ZN14Server_network25process_team_change_eventERKiS1_: identical guards, store order, broadcast loop and force_kill call; target hoists a/b into rbp/edi and spills the param pointers at entry while ours reloads them from the spill slots (227 vs 223 bytes)
void Server_network::process_team_change_event(const int &a, const int &b)
{
    Network_player &p = multiplayer_data.players[a];
    if (p.team_no == b || b > 3)
        return;
    bool was_mode1 = basic_game.mode == 1;
    p.team_no = b;
    if (was_mode1)
        return;
    MPL_event event;
    network_manager.get_notify_change_team_event(event, a, b);
    for (Network_player *q = multiplayer_data.players + 1; q != multiplayer_data.players + 250; q++)
        q->add_event_to_send(event);
    force_kill_player_agent(multiplayer_data.players[a]);
}

void Server_network::process_server_settings_change_event(const int &a, const int &b, const int &c)
{
    network_manager.f14 = a;
    network_manager.f0 = b;
    network_manager.f1c = c;
    if ((unsigned)(basic_game.mode - 2) <= 1u)
    {
        MPL_event event;
        network_manager.get_server_settings_event(event, network_manager.f14, network_manager.f0,
                                                  network_manager.f1c);
        for (Network_player *p = network_players; p != network_players + 249; p++)
            p->add_event_to_send(event);
    }
}

void Server_network::process_troop_change_event(const int &a, const int &b)
{
    if (network_players[a].troop_no != b)
    {
        if (b == -1 || b < *(int *)((char *)cur_game + 0x141b0))
        {
            bool b2 = basic_game.mode != 1;
            network_players[a].troop_no = b;
            if (b2)
            {
                MPL_event event;
                network_manager.get_notify_change_troop_event(event, a, b);
                for (Network_player *p = network_players; p != network_players + 249; p++)
                    p->add_event_to_send(event);
            }
        }
    }
}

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

// WBRE_EQUIV _ZN14Server_network20handle_packet_lossesEv: vector erase expanded to raw memmove/finish-pointer form to preserve the target finish update via the memmove return; register allocation still differs (begin/new-last held in rcx/rsi vs rsi/r12)
void Server_network::handle_packet_losses()
{
    double now = DXUtil_Timer(TIMER_GETAPPTIME);
    Network_player *player = multiplayer_data.players + 1;
    for (; player != multiplayer_data.players + 250; player++)
    {
        if (player->status == 0)
            continue;
        std::vector<Packet_contents_rec *> &unacked = player->unacked_packets;
        for (int i = 0; i < (unsigned int)unacked.size(); i++)
        {
            double cutoff = now - 3.0;
            Packet_contents_rec **begin = *(Packet_contents_rec ***)&unacked;
            Packet_contents_rec **finish = *((Packet_contents_rec ***)&unacked + 1);
            Packet_contents_rec **pos = begin + i;
            if (cutoff > (*pos)->timestamp)
            {
                Packet_contents_rec *rec = *pos;
                Packet_contents_rec **next = pos + 1;
                Packet_contents_rec **end = finish;
                if (next != end)
                    end = (Packet_contents_rec **)memmove(pos, next, (char *)end - (char *)next);
                else
                    end = pos;
                *((Packet_contents_rec ***)&unacked + 1) = end + (finish - next);
                player->resent_packets.push_back(rec);
                player->resent_packet_count++;
            }
        }
    }
}

// A client picked up a dropped scene prop: if the picking agent is close enough
// the prop goes into its inventory, its trigger -53 fires and the prop is
// deleted.
// WBRE_EQUIV _ZN14Server_network26process_pick_up_item_eventERKiS1_: identical guards, distance test, equip call, trigger_params stores, -53 trigger pass and delete; target keeps an accumulating trigger pointer and a rotated dispatch loop while ours rotates differently (901 vs 940 bytes)
void Server_network::process_pick_up_item_event(const int &agent_no, const int &instance_no)
{
    if (instance_no < 0 || instance_no >= cur_mission->mission_objects.num_allocated)
        return;
    Mission_object &object = cur_mission->mission_objects[instance_no];
    if (!object.valid)
        return;
    if (!basic_game.is_mission_object_meta_type_spawned_item(object.meta_type))
        return;
    if (agent_no < 0 || agent_no >= cur_mission->agents.num_allocated)
        return;
    Agent &agent = cur_mission->agents[agent_no];
    if (!*(int *)((char *)&agent + 0x08) || *(int *)((char *)&agent + 0x34) != 1 ||
        *(int *)((char *)&agent + 0x2c) != 0)
        return;

    float *pos = object.entity ? (float *)((char *)object.entity + 0x98) : (float *)((char *)&object + 0x4c);
    int kind = object.sub_kind_no;
    if (kind < 0 || kind >= num_item_kinds)
        return;

    float dz = agent.get_eye_height() + agent.position.z - pos[2];
    float dy = 0.0f + agent.position.y - pos[1];
    float dx = 0.0f + agent.position.x - pos[0];
    if (!(dz * dz + (dx * dx + dy * dy) < 12.25f))
        return;

    Item dropped;
    dropped.item_id = kind;
    dropped.cur_ammo = object.m_258;
    if (!cur_mission->agent_equip_dropped_item(agent_no, dropped))
        return;

    if (basic_game.mode != 1)
    {
        basic_game.trigger_params[0] = agent_no;
        basic_game.trigger_params[1] = kind;
        basic_game.trigger_params[2] = instance_no;
        Mission_template &mt = mission_templates[cur_mission->mission_template_no];
        for (int i = 0; i < mt.num_triggers; i++)
        {
            Mission_trigger &t = mt.triggers[i];
            if (t.status == 2)
            {
                if (disconnect_trigger_elapsed(t.rearm_timer_type, t.rearm_msec) >= t.rearm_interval)
                {
                    t.status = 0;
                    t.check_msec = rgl_cur_msec[t.check_timer_type];
                }
                else
                    continue;
            }
            if (t.status == 0)
            {
                float v = t.check_interval;
                if (!(-0.1f >= v))
                    continue;
                float f = floorf(v);
                int id = (int)f + 1;
                if (v - f <= 0.5f)
                    id = (int)f;
                if (id != -0x35)
                    continue;
                if (t.conditions.run(id))
                {
                    t.status = 2;
                    t.rearm_msec = rgl_cur_msec[t.rearm_timer_type];
                    t.consequences.run(id);
                    continue;
                }
            }
            if (t.status == 1 && disconnect_trigger_elapsed(t.delay_timer_type, t.delay_msec) >= t.delay)
            {
                t.status = 2;
                t.rearm_msec = rgl_cur_msec[t.rearm_timer_type];
                t.consequences.run(-0x35);
            }
        }
    }

    bool broadcast = true;
    cur_mission->delete_mission_object(instance_no, broadcast);
}

// Pulls queued server commands from the network host and, for every connected
// player slot, applies its queued input packets or drops it when its packets
// stopped arriving.
// WBRE_EQUIV _ZN14Server_network38server_consume_inputs_from_multiplayerEv: identical host pump, per-slot timeout ladder, queued-packet dispatch, attack-flag rewrite and trailing flag store; target keeps the loop index/player pointer in registers with a rotated dispatch and a 0x58 frame while ours rotates the branch and spills (947 vs 1016 bytes)
void Server_network::server_consume_inputs_from_multiplayer()
{
    char *nm = (char *)&network_manager;
    void *host = *(void **)(nm + 0xd0);
    if (host == 0)
        return;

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
        } lock(*(rglCritical_section *)(nm + 0x60));

        bool received_flag = true;
        int count = 0;
        while (true)
        {
            int received = mbnet_protocol_receive_incoming_commands(host, &received_flag);
            if (count >= 1000 || received <= 0)
                break;
            count++;
        }

        double now = DXUtil_Timer(TIMER_GETAPPTIME);
        for (int player_no = 1; player_no < 250; player_no++)
        {
            char *player = (char *)&multiplayer_data.players[player_no];
            int status = *(int *)player;
            if (status == 0)
                continue;

            double cutoff = status == 2 ? now - 20.0 : now - 3.0;
            if (cutoff > *(double *)(player + 0xf4d0))
            {
                disconnect_player_immediate(player_no);
                continue;
            }

            if (*(char *)(player + 0x20) != 0)
            {
                if (now - 1.0 > *(double *)(player + 0xf4d0))
                {
                    disconnect_player_immediate(player_no);
                    continue;
                }
                int timer_type = *(int *)(player + 0x28);
                long long elapsed_msec = (long long)rgl_cur_msec[timer_type] - *(long long *)(player + 0x30);
                float elapsed_seconds = (float)elapsed_msec / 100000.0f;
                if (!(elapsed_seconds < 0.0f))
                {
                    disconnect_player_immediate(player_no);
                    continue;
                }
            }

            Control_rec control;
            control.set_default();

            int packets = *(int *)(player + 0xf1a8);
            if (packets > 0)
            {
                for (int j = 0; j < packets; j++)
                {
                    char *buffer = player + 0x7908 + j * 0x608;
                    if (*(int *)(buffer + 0x5f8) <= 1)
                        continue;
                    int agent_no = *(int *)(player + 0xf384);
                    if (agent_no >= 0 && agent_no < cur_mission->agents.num_allocated &&
                        cur_mission->agents[agent_no].valid)
                        control.agent_flags_hi =
                            *(unsigned int *)((char *)&cur_mission->agents[agent_no] + 0x9494);
                    receive_client_actions(*(Network_buffer *)buffer, control, player_no);

                    agent_no = *(int *)(player + 0xf384);
                    if (agent_no < 0 || agent_no >= cur_mission->agents.num_allocated)
                        continue;
                    Agent &agent = cur_mission->agents[agent_no];
                    if (!*(int *)((char *)&agent + 0x08) || *(int *)((char *)&agent + 0x2c) != 0)
                        continue;
                    agent.set_look_dir_z_server(control.look_dir.z);
                    agent.set_look_dirf_server(control.look_yaw_extra);

                    unsigned int flags = control.agent_flags_hi;
                    if ((flags & 0x1e00) != 0)
                    {
                        // unarmed (no item) also takes the rewrite; only the unsigned type ranges 8..10
                        // and 16..17 (ranged/thrown) skip it
                        bool skip = false;
                        if (agent.get_weapon_item(0).item_id >= 0)
                        {
                            unsigned int type =
                                (unsigned char)item_kinds[agent.get_weapon_item(0).item_id].properties;
                            skip = type - 8 <= 2 || type - 0x10 <= 1;
                        }
                        if (!skip)
                        {
                            int dir = agent.attack_control_to_attack_dir(flags);
                            flags &= 0xffffe1ff;
                            if (agent.check_attack_dir_validity(0, dir))
                                flags |= agent.attack_dir_to_movement_flag(dir);
                        }
                    }
                    *(unsigned int *)((char *)&agent + 0x9494) = flags;
                    *(int *)((char *)&agent + 0x9490) = control.agent_flags_lo;
                }
            }

            *(int *)(player + 0xf1a8) = 0;
        }

        *(int *)((char *)&multiplayer_data + 0xfdb5c4) = 1;
    }
}
