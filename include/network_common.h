// Reconstructed Network_common: static helper functions for network
// serialization bit-width calculation.

#ifndef WBRE_NETWORK_COMMON_H
#define WBRE_NETWORK_COMMON_H

class Network_buffer;

class Network_common
{
  public:
    static int get_num_bits_required_for_unsigned_amount(unsigned int amount);
    static int get_num_bits_required_for_signed_amount(unsigned int amount);
    static int get_minimum_event_first_sent_packet_no(int const &player_no);
    static void packet_add_id(int const &packet_id, Network_buffer &buffer);
};

#endif
