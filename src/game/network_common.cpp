// Network_common: out-of-line (global) bit-width calculation helpers.

#include "../../include/network_common.h"
#include "../../include/client_network.h"
#include "../../include/network_player.h"

class Multiplayer_data;
extern Multiplayer_data multiplayer_data;

int Network_common::get_num_bits_required_for_unsigned_amount(unsigned int amount)
{
    int count = 0;
    while (amount)
    {
        count++;
        amount >>= 1;
    }
    return count;
}

// WBRE_EQUIV _ZN14Network_common39get_num_bits_required_for_signed_amountEj: GCC lays the zero-return block out at the entry instead of out-of-line at the end (plus padding/`repz ret` differences); the loop body is byte-identical and control flow is identical.
int Network_common::get_num_bits_required_for_signed_amount(unsigned int amount)
{
    if (amount == 0)
        return 1;
    int count = 0;
    do
    {
        amount >>= 1;
        count++;
    } while (amount);
    return count + 1;
}

// WBRE_EQUIV _ZN14Network_common38get_minimum_event_first_sent_packet_noERKi: the minimum-update
// is the same conditional move with reversed compare operands (`cmp ecx,eax; cmovl` vs `cmp
// eax,ecx; cmovg`); everything else is byte-identical.
int Network_common::get_minimum_event_first_sent_packet_no(int const &player_no)
{
    // Multiplayer_data::field_fdb5c0 (multiplayer_data.h clashes with network_player.h): the binary's own field
    int minimum = *(int const *)((char const *)&multiplayer_data + 0xfdb5c0);
    Network_player const &player = ((Network_player *)0x3117f78)[player_no];
    std::vector<MPL_event> const &events = player.events;
    for (size_t i = 0; i < events.size(); i++)
    {
        int packet_no = events[i].first_sent_packet_no;
        if (packet_no != 0 && packet_no < minimum)
            minimum = packet_no;
    }
    return minimum;
}
