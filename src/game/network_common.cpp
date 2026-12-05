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
