// Client_network: sends each active player's local control inputs to the
// server once per frame, while the network critical section is held.

#include "../../include/client_network.h"
#include "../../include/mission.h"
#include "../../include/multiplayer_data.h"

extern Network_manager network_manager;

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
