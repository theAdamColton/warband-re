// Network_common: out-of-line (global) bit-width calculation helpers.

#include "../../include/network_common.h"
#include "../../include/client_network.h"
#include "../../include/network_buffer.h"
#include "../../include/network_player.h"

// The outgoing packet-sequence counter (0x40f33e0; the first field of the
// movement-data block Client_network reads and network_manager's server
// counter); addressed in place, never copied.
static int &packet_seq = *(int *)0x40f33e0;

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

// Adds the packet id to the buffer's header: the sequence counter as a
// 1-based value modulo 65500, or 0 when the counter is zero. The id argument
// is not used by the original.
// WBRE_EQUIV _ZN14Network_common13packet_add_idERKiR14Network_buffer: identical stores, modulo sequence and
// bit-append logic; only codegen differs (branch polarity: the target falls through to the zero-id branch
// and jumps to the value branch, ours is the reverse; plus register allocation/scheduling differences,
// 656B vs 648B)
void Network_common::packet_add_id(int const &packet_id, Network_buffer &buffer)
{
    int seq = packet_seq;
    buffer.f0_ = seq;
    if (seq != 0)
    {
        unsigned short value = (unsigned short)((unsigned int)(seq - 1) % 65500u + 1u);
        buffer.ensure_capacity(buffer.num_bits_ + 16);
        append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.write_bit_, value, 16);
        buffer.num_bits_ += 16;
    }
    else
    {
        unsigned short value = 0;
        buffer.ensure_capacity(buffer.num_bits_ + 16);
        append_bits_from_uint32_to_buffer((unsigned int *)buffer.ptr_, buffer.write_bit_, value, 16);
        buffer.num_bits_ += 16;
    }
}
