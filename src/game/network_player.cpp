// Network_player out-of-line (global) methods. See include/network_player.h
// for the class layout.

#include "../../include/network_player.h"

struct Multiplayer_data
{
    char pad_0[0xf4];
    int active_players;    // 0xf4
    int connected_players; // 0xf8
};
extern Multiplayer_data multiplayer_data;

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
    for (unsigned long i = 0; unacked_packets.size() > i; i++)
        resent_packets.push_back(unacked_packets[i]);
    unacked_packets.clear();
    queue_a.clear();
    queue_b.clear();
    field_f548 = 0;
    field_f4e0 = 0x8000000000000001ULL;
    field_f508 = 0;
}
