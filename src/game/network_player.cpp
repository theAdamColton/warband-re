// Network_player out-of-line (global) methods. See include/network_player.h
// for the class layout.

#include "../../include/network_player.h"

#include "../../include/agent.h"
#include "../../include/item.h"
#define WBRE_NO_MISSION_DELETE_OBJECT_DEF
#include "../../include/mission.h"
#undef WBRE_NO_MISSION_DELETE_OBJECT_DEF

struct Multiplayer_data
{
    char pad_0[0xf0];
    int selected_player_no; // 0xf0 -1 = none
    int active_players;     // 0xf4
    int connected_players;  // 0xf8
};
extern Multiplayer_data multiplayer_data;

// Raw view of the events vector's libstdc++ internals (std::vector hides them).
struct MPL_event_vector_raw
{
    MPL_event *start;  // 0x00 _M_start
    MPL_event *finish; // 0x08 _M_finish
    MPL_event *end;    // 0x10 _M_end_of_storage
};

// _M_emplace_back_aux is protected in std::vector; reach it through inheritance.
struct MPL_event_vector_aux : std::vector<MPL_event>
{
    void grow(MPL_event const &event)
    {
        _M_emplace_back_aux(event);
    }
};

// WBRE_EQUIV _ZN14Network_player17add_event_to_sendERK9MPL_event: identical logic and calls; GCC 5.4
// specializes the null-slot path into a direct store of 0x228 (target shares the reload/add/store
// tail across both paths) and uses lea for the increment (target: add); block layout/scheduling only.
void Network_player::add_event_to_send(MPL_event const &event)
{
    if (disconnecting)
        return;
    if (basic_game.mode == 1)
    {
        int player_no = multiplayer_data.selected_player_no;
        if (player_no < 0)
            return;
        if (((Network_player *)0x3117f78)[player_no].team_chat_state != 1)
            return;
    }
    else
    {
        if (status != 2)
            return;
        if (team_chat_state != 1)
            return;
    }
    MPL_event_vector_raw *events_raw = (MPL_event_vector_raw *)&events;
    MPL_event *slot = events_raw->finish;
    if (slot == events_raw->end)
    {
        ((MPL_event_vector_aux *)&events)->grow(event);
        return;
    }
    if (slot)
    {
        *slot = event;
        slot = events_raw->finish;
    }
    events_raw->finish = slot + 1;
}

void Network_player::buy_item(int const &a, int const &b)
{
    bought_item_ids[a] = b;
}

void Network_player::pick_item_up(int const &a, int const &b)
{
    bought_item_ids[a] = b;
    item_slot_picked[a] = 1;
}

bool Network_player::item_slot_is_picked_up(int const &a) const
{
    return item_slot_picked[a] > 0;
}

void Network_player::reset_bought_item_ids()
{
    int *p = bought_item_ids;
    while (p != item_slot_picked)
    {
        *p = -1;
        p[9] = 0;
        ++p;
    }
}

void Network_player::set_active_state(int state)
{
    if (status == 1)
        multiplayer_data.connected_players--;
    if (status == 2)
    {
        multiplayer_data.connected_players--;
        multiplayer_data.active_players--;
    }
    status = state;
    if (state == 1)
        multiplayer_data.connected_players++;
    if (state == 2)
    {
        multiplayer_data.connected_players++;
        multiplayer_data.active_players++;
    }
}

// WBRE_EQUIV _ZN14Network_player17reset_packet_dataEv: loop back-edge uses `cmp i,size; jb` instead of the original `cmp size,i; ja`, and clear() schedules `mov rbp,begin` after `je` (register/scheduling only)
void Network_player::reset_packet_data()
{
    field_f360 = 0;
    field_f364 = 0;
    field_f380 = 0;
    events.clear();
    field_f428 = field_f420;
    field_f438 = 0;
    field_f370 = field_f368;
    for (unsigned long i = 0; packets.unacked.size() > i; i++)
        packets.resent.push_back(packets.unacked[i]);
    packets.unacked.clear();
    queue[0].clear();
    queue[1].clear();
    field_f548 = 0;
    field_f4e0 = 0x8000000000000001ULL;
    field_f508 = 0;
}

// WBRE_EQUIV _ZN14Network_player5resetEv: identical field stores, calls and loops; our GCC emits the
// two equality loops with reversed comparison operands (`cmp rax,rdx` vs target `cmp rdx,rax`), omits the
// target's loop-alignment nop padding and uses the PIC address form for rgl_cur_msec (codegen only).
void Network_player::reset()
{
    char *base = (char *)this;

    base[0xf381] = 0;
    base[0xf558] = 0;
    *(int *)(base + 0xf384) = -1;
    base[0xf388] = 0;
    *(int *)(base + 0xf38c) = 2;
    *(int *)(base + 0xf390) = -1;
    *(int *)(base + 0xf394) = 0;
    *(int *)(base + 0xf398) = 0;
    *(int *)(base + 0xf39c) = 0;
    *(short *)(base + 0xf510) = 0;
    *(short *)(base + 0xf512) = 0;
    *(short *)(base + 0xf514) = 0;
    *(int *)(base + 0xf4e8) = 0;
    *(int *)(base + 0xf4ec) = 0;
    *(int *)(base + 0xf4f0) = 0;
    *(int *)(base + 0xf4f8) = 0;
    *(int *)(base + 0xf4fc) = 0;
    *(int *)(base + 0xf500) = 0;
    for (int *p = bought_item_ids; p != item_slot_picked; ++p)
    {
        *p = -1;
        p[9] = 0;
    }
    *(int *)(base + 0xf1b0) = 0;
    *(void **)(base + 0xf3f8) = *(void **)(base + 0xf3f0);
    *(void **)(base + 0xf320) = *(void **)(base + 0xf318);
    string_f1b8 = "UNASSIGNED";
    *(int *)(base + 0xf2e8) = 0;
    *(int *)(base + 0xf2ec) = -1;
    set_active_state(0);
    *(void **)(base + 0x18) = 0;
    base[0x20] = 0;
    *(void **)(base + 0xf478) = *(void **)(base + 0xf470);
    *(double *)(base + 0x40) = -1000.0;
    *(void **)(base + 0x38) = 0;
    base[0x48] = 0;
    *(void **)(base + 0xf2f0) = 0;
    *(void **)(base + 0xf2f8) = 0;
    *(void **)(base + 0xf300) = 0;
    *(void **)(base + 0xf308) = 0;
    *(int *)(base + 0xf310) = 0;
    *(int *)(base + 0xf314) = 0;
    base[0xf3a0] = 0;
    base[0xf3a1] = 0;
    *(void **)(base + 0xf4d0) = 0;
    *(void **)(base + 0xf4d8) = 0;
    *(void **)(base + 0xf490) = *(void **)(base + 0xf488);
    field_f4a0.clear();
    *(int *)(base + 0xf518) = 0;
    *(double *)(base + 0xf528) = -1000.0;
    *(short *)(base + 0xf516) = 0;
    *(int *)(base + 0xf51c) = 0;
    *(void **)(base + 0xf4c0) = *(void **)(base + 0xf4b8);
    base[0xf520] = 0;
    *(void **)(base + 0xf530) = 0;
    *(int *)(base + 0xf544) = 100000;
    *(int *)(base + 0xf53c) = 200;
    find_packet_size_and_average_dt_to_send_packet();
    *(int *)(base + 0xf56c) = 0;
    *(int *)(base + 0xf564) = 0;
    *(int *)(base + 0xf568) = 0;
    *(int *)(base + 0xf570) = 0;
    for (char *p = base + 0xf574; p != base + 0xf894; p += 4)
    {
        *(float *)p = -1.0f;
        *(int *)(p + 0x320) = 0;
    }
    reset_packet_data();
    *(int *)(base + 0x54) = 0;
    *(int *)(base + 0x7900) = 0;
    *(short *)(base + 0x50) = 0;
    *(int *)(base + 0xf1a8) = 0;
    *(int *)(base + 0xf55c) = 0;
    *(int *)(base + 0xf560) = 0;
    *(void **)(base + 0xfbb8) = 0;
    base[0x103c4] = 0;
    *(int *)(base + 0x103c0) = 0;
    disconnect_msec = rgl_cur_msec[disconnect_timer_type];
}

// WBRE_WIP _ZNK14Network_player27get_value_of_original_itemsEv: register allocation and loop strength reduction only (target keeps the agent-chunk pointer live and spills the agent base; ours keeps the agent base live and indexes the slot array) [demoted seed=0xec308dc7623c934: run #13 (small): return (i32) differs: target=0x1 vs ours=0x2]
int Network_player::get_value_of_original_items() const
{
    int value = 0;
    int agent_no = field_f384;
    const Agent &agent = cur_mission->agents[agent_no];
    for (int i = 0; i < 8; i++)
    {
        const Item &item = agent.item_slot[i];
        int item_id = item.item_id;
        if (item_id >= 0 && agent.item_slot_flag[i] && !item_is_default(item.item_id))
            value += item_kinds[item_id].value;
    }

    for (int i = 0; i < cur_mission->agents.num; i++)
    {
        if (!cur_mission->agents[i].valid)
            continue;
        const Agent &player_agent = cur_mission->agents[i];
        if (player_agent.field_128 == agent_no && player_agent.status == 1)
        {
            if ((player_agent.horse_agent_no == i ||
                 (cur_mission->agents.is_valid(i) &&
                  !cur_mission->agents.is_valid(player_agent.horse_agent_no))) &&
                agent.item_slot[8].item_id >= 0)
                value += item_kinds[agent.item_slot[8].item_id].value;
            break;
        }
    }
    return value;
}
