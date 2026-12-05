// Out-of-line (global) Network_buffer position helpers. See
// include/network_buffer.h for the class layout and the bit-stream helpers.

#include "../../include/network_buffer.h"

// Like read_vec3, but the first parameter is unused; the bits == 32 path
// copies the raw 96-bit block (its w component stays untouched).
// WBRE_EQUIV _ZN14Network_buffer13read_positionERKiS1_RKfS3_: register allocation and instruction
// scheduling of the three inlined bit reads differ (and the inlined read_bits_from_buffer body is a
// byte shorter here); identical logic
rglVec3 Network_buffer::read_position(int const &unused, int const &bits, float const &min,
                                      float const &scale)
{
    if (write_bit_ + bits * 3 > num_bits_)
    {
        rglVec3 v;
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        return v;
    }
    if (bits == 32)
    {
        rglVec3 v;
        int ninety_six = 0x60;
        int zero = 0;
        read_bits_from_buffer(ptr_, write_bit_, &v, ninety_six, zero);
        return v;
    }
    unsigned int x = 0;
    unsigned int y = 0;
    unsigned int z = 0;
    int sign_bits = 0;
    read_bits_from_buffer_to_uint32((unsigned int const *)ptr_, write_bit_, x, bits, sign_bits);
    read_bits_from_buffer_to_uint32((unsigned int const *)ptr_, write_bit_, y, bits, sign_bits);
    read_bits_from_buffer_to_uint32((unsigned int const *)ptr_, write_bit_, z, bits, sign_bits);
    rglVec3 v;
    v.x = (float)x * scale + min;
    v.y = (float)y * scale + min;
    v.z = (float)z * scale + min;
    v.w = 0.0f;
    return v;
}

// The inverse of read_position: the first parameter is unused; at 32 bits the
// whole block is copied raw (only its first 12 bytes matter), otherwise each
// component is quantised to (value - min) / scale.
// WBRE_EQUIV _ZN14Network_buffer15append_positionERKiRK7rglVec3S1_RKfS6_: register allocation (r13/rbp
// swap) and instruction scheduling of the quantisation and bit writes differ; identical logic
void Network_buffer::append_position(int const &unused, rglVec3 const &v, int const &bits, float const &min,
                                     float const &scale)
{
    ensure_capacity(num_bits_ + bits * 3);
    if (bits == 32)
    {
        append_bits_to_buffer(ptr_, write_bit_, &v, 0x60);
    }
    else
    {
        int x = (int)((v.x - min) / scale);
        int y = (int)((v.y - min) / scale);
        int z = (int)((v.z - min) / scale);
        append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, x, bits);
        append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, y, bits);
        append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, z, bits);
    }
    num_bits_ += bits * 3;
}