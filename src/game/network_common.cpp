// Network_common: out-of-line (global) bit-width calculation helpers.

#include "../../include/network_common.h"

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
