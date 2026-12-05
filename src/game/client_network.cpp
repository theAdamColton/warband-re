// Client_network: sends each active player's local control inputs to the
// server once per frame, while the network critical section is held.

#include "../../include/client_network.h"
#include "../../include/mission.h"
#include "../../include/multiplayer_data.h"
#include "../../include/network_buffer.h"
#include "../rgl/rgl_timer.h"

extern Network_manager network_manager;

// WBRE_EQUIV _ZN14Client_network27disconnect_player_immediateERKi: same set_active_state(0),
// 5s disconnect timeout and reset() on the player at 0x3117f78 + index*0x103c8; the original keeps the
// scaled index in rbx and folds the table base into the field displacements while this compiles the
// element address into one register (frame/register allocation only).
void Client_network::disconnect_player_immediate(int const &player_no)
{
    Network_player &player = ((Network_player *)0x3117f78)[player_no];
    player.set_active_state(0);
    player.disconnect_msec = rgl_cur_msec[player.disconnect_timer_type] + 5000000;
    player.reset();
}

struct Client_network_lock
{
    rglCritical_section &cs_;
    Client_network_lock(rglCritical_section &cs) : cs_(cs)
    {
        cs_.enter(true);
    }
    ~Client_network_lock()
    {
        cs_.leave(true);
    }
};

// WBRE_EQUIV _ZN14Client_network41client_produce_outputs_to_multiplayer_allEv: only a 4-byte loop-latch
// alignment nop plus the inverted test/branch in the flag-i dispatch differ; same control flow, frame,
// calls and Control_rec copy.
void Client_network::client_produce_outputs_to_multiplayer_all()
{
    char *nm = (char *)&network_manager;
    Client_network_lock lock(*(rglCritical_section *)(nm + 0x60));
    ++multiplayer_data.field_fdb5c0;

    for (int i = 0; i < 250; i++)
    {
        if (multiplayer_data.field_54 == 0)
        {
            if (i != 0)
                continue;
        }
        else
        {
            if (i == 0)
                continue;
        }
        if (multiplayer_data.players[i].status == 0)
            continue;

        Control_rec control;
        bool alive;
        if (cur_game != 0 && cur_mission != 0 && cur_mission->player_agent_no >= 0)
        {
            Agent &agent = cur_mission->agents[cur_mission->player_agent_no];
            control = *(Control_rec const *)&agent.look_yaw_extra;
            alive = true;
        }
        else
        {
            control.set_default();
            alive = false;
        }

        if (!((Client_network *)(nm + 0x170))->send_actions_to_server(i, alive, control))
            network_manager.disconnect();
    }
}

// The player movement packet the server last sent (read by read_player_movement_data).
int client_network_0x40f33f8;

// Re-applies the last received movement packet to the local player's agent.
static void apply_player_movement_data_inner()
{
    client_network_0x40f33f8 = 0;
    int agent_no = cur_mission->player_agent_no;
    if (agent_no < 0 || !cur_mission->m_59cf8)
        return;
    Agent &agent = cur_mission->agents[agent_no];
    if (agent.horse_agent_no < 0)
        cur_mission->set_player_position_client(agent_no);
    else
        cur_mission->set_player_horse_position_client(agent.horse_agent_no);
}

// WBRE_WIP _ZN14Client_network26apply_player_movement_dataEv: the original is a
// 18-byte thunk that jumps to an unnamed out-of-line copy of this body at
// 0xe91960; our helper is inlined into the thunk instead.
void Client_network::apply_player_movement_data()
{
    if (client_network_0x40f33f8 == 0)
        return;
    apply_player_movement_data_inner();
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
extern "C" int mbnet_protocol_receive_incoming_commands(void *host, bool *flag);

// WBRE_EQUIV _ZN14Client_network38client_consume_inputs_from_multiplayerERKb: identical host-pump, timeout
// (20s/3s/1s plus disconnect-timer elapsed check), indexed packet dispatch/reset and trailing flag store;
// remaining diff is loop form/register allocation and branch polarity (this/host/flag in rbp/r12/r13 vs
// r12/r13/rbp, pointer vs re-indexed packet loop, seta vs ja on the elapsed float compare).
// Pulls queued packets from the network host and dispatches them for every
// active player slot, disconnecting a slot whose packet has not arrived in time.
void Client_network::client_consume_inputs_from_multiplayer(bool const &flag)
{
    char *nm = (char *)&network_manager;
    Client_network_lock lock(*(rglCritical_section *)(nm + 0x60));

    void *host = *(void **)(nm + 0xd0);
    if (host != 0 && multiplayer_data.field_54 == 0)
    {
        bool received_flag = true;
        int count = 0;
        while (true)
        {
            int received = mbnet_protocol_receive_incoming_commands(host, &received_flag);
            if (count >= 1000 || received <= 0)
                break;
            count++;
        }
    }

    double now = DXUtil_Timer(TIMER_GETAPPTIME);
    for (int i = 0; i < 250; i++)
    {
        if (multiplayer_data.field_54 == 0)
        {
            if (i != 0)
                continue;
        }
        else
        {
            if (i == 0)
                continue;
        }

        char *player = (char *)&multiplayer_data.players[i];
        int status = *(int *)player;
        if (status == 0)
            continue;

        if (status == 2)
        {
            if (now - 20.0 > *(double *)((char *)&multiplayer_data.players[i] + 0xf4d0))
            {
                disconnect_player_immediate(i);
                continue;
            }
        }
        else if (now - 3.0 > *(double *)((char *)&multiplayer_data.players[i] + 0xf4d0))
        {
            disconnect_player_immediate(i);
            continue;
        }

        if (*(char *)((char *)&multiplayer_data.players[i] + 0x20) != 0)
        {
            if (now - 1.0 > *(double *)((char *)&multiplayer_data.players[i] + 0xf4d0))
            {
                disconnect_player_immediate(i);
                continue;
            }
            int timer_type = *(int *)((char *)&multiplayer_data.players[i] + 0x28);
            long long elapsed_msec = (long long)rgl_cur_msec[timer_type] -
                                     *(long long *)((char *)&multiplayer_data.players[i] + 0x30);
            float elapsed_seconds = (float)elapsed_msec / 100000.0f;
            if (!(elapsed_seconds < 0.0f))
            {
                disconnect_player_immediate(i);
                continue;
            }
        }

        for (int j = 0; j < *(int *)((char *)&multiplayer_data.players[i] + 0xf1a8); j++)
            network_client_process_incoming_packet(
                i, *(Network_buffer *)((char *)&multiplayer_data.players[i] + 0x7908 + j * 0x608), flag);

        *(int *)((char *)&multiplayer_data.players[i] + 0xf1a8) = 0;
    }

    *(int *)((char *)&multiplayer_data.field_fdb5c0 + 4) = 1;
}

// The client-side per-cell tables the server pushes to us: two tables of
// 0x34-byte cells, one std::vector each, inside the multiplayer block.
struct Client_data_cell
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
    int f30;
};

struct Client_table_block
{
    char pad_0[0xfdb330];
    std::vector<Client_data_cell> client_tables_[2];
};

// WBRE_EQUIV _ZN14Client_network27reset_table_data_to_defaultERKiS1_: identical entry store, the a==0
// remainder switch over the same 29 cases (jump table at 0x1432780 vs ours locally emitted) and the a==1
// parity stores; block order and branch polarity differ (register allocation only).
void Client_network::reset_table_data_to_default(int const &table, int const &index)
{
    Client_table_block &block = *reinterpret_cast<Client_table_block *>(&multiplayer_data);
    block.client_tables_[table][index].f2c = 0;
    if (table == 0)
    {
        int r = index % basic_game.server_table_widths[0];
        if ((unsigned int)r <= 28)
        {
            switch (r)
            {
            case 0:
                block.client_tables_[0][index].f0c = 0;
                block.client_tables_[0][index].f10 = 0;
                block.client_tables_[0][index].f14 = 0;
                break;
            case 1:
                block.client_tables_[0][index].f04 = 0;
                break;
            case 2:
                block.client_tables_[0][index].f04 = 0;
                break;
            case 3:
                block.client_tables_[0][index].f00 = 1;
                break;
            case 4:
                block.client_tables_[0][index].f00 = -2;
                break;
            case 5:
                block.client_tables_[0][index].f00 = -2;
                break;
            case 6:
                block.client_tables_[0][index].f04 = 0;
                break;
            case 7:
                block.client_tables_[0][index].f04 = 0;
                break;
            case 8:
                block.client_tables_[0][index].f00 = -1;
                break;
            case 9:
                block.client_tables_[0][index].f00 = -1;
                break;
            case 10:
                block.client_tables_[0][index].f00 = 0;
                break;
            case 11:
                block.client_tables_[0][index].f00 = 0;
                break;
            case 12:
                block.client_tables_[0][index].f00 = 0;
                break;
            case 13:
                block.client_tables_[0][index].f00 = 0;
                break;
            case 14:
                block.client_tables_[0][index].f00 = 0;
                break;
            case 15:
                block.client_tables_[0][index].f00 = 0;
                break;
            case 16:
                block.client_tables_[0][index].f00 = 0;
                break;
            case 17:
                block.client_tables_[0][index].f00 = 0;
                break;
            case 18:
                block.client_tables_[0][index].f00 = -1;
                break;
            case 19:
                block.client_tables_[0][index].f00 = -1;
                break;
            case 20:
                block.client_tables_[0][index].f00 = -1;
                break;
            case 21:
                block.client_tables_[0][index].f00 = -1;
                break;
            case 22:
                block.client_tables_[0][index].f00 = 0;
                break;
            case 23:
                block.client_tables_[0][index].f00 = 0;
                break;
            case 24:
                block.client_tables_[0][index].f00 = 0;
                break;
            case 25:
                block.client_tables_[0][index].f00 = 0;
                break;
            case 26:
                block.client_tables_[0][index].f00 = 0;
                break;
            case 27:
                block.client_tables_[0][index].f00 = -1;
                break;
            case 28:
                block.client_tables_[0][index].f00 = 0;
                break;
            }
        }
    }
    else if (table == 1)
    {
        int t = (unsigned int)index >> 31;
        int r = ((index + t) & 1) - t;
        if (r == 0)
            block.client_tables_[1][index].f00 = 0;
        else if (r == 1)
            block.client_tables_[1][index].f08 = 0;
    }
}
