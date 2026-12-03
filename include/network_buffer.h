// Network_buffer: a growable bit stream (0x608 bytes). Bits are written into
// 32-bit words at write_bit_; num_bits_ is the total payload size and
// capacity_bits_ the allocated size. The storage starts as the inline array
// and moves to a heap block (owned through heap_) when it outgrows it.

#ifndef WBRE_NETWORK_BUFFER_H
#define WBRE_NETWORK_BUFFER_H

#include <cstring>

#include "basic_game.h"

// Writes the low `bits` bits of value into the word stream at bit position
// pos (spilling into the next word when it crosses a boundary).
inline void append_bits_from_uint32_to_buffer(unsigned int *buffer, int &pos, unsigned int const &value,
                                              unsigned int const &bits)
{
    unsigned int word = pos >> 5;
    unsigned int shift = pos & 0x1f;
    if (shift == 0)
        buffer[word] = value;
    else
    {
        int n = 32 - shift;
        if (n > (int)bits)
            n = bits;
        buffer[word] = (~(basic_game.bit_masks[(unsigned int)n] << shift) & buffer[word]) | (value << shift);
        if ((unsigned int)n < bits)
        {
            unsigned int mask = basic_game.bit_masks[bits - n];
            unsigned int hi = value & (mask << n);
            hi >>= n;
            buffer[word + 1] = (buffer[word + 1] & ~mask) | hi;
        }
    }
    pos += bits;
}

// WBRE_EQUIV _Z31read_bits_from_buffer_to_uint32PKjRiRjRKiS4_: 1 byte short; the original keeps &bits
// in rbx and computes word*4 inside the spill branch (register/scheduling only)
// Reads `bits` bits at bit position pos into value; when sign_bits exceeds
// bits and the top read bit is set, the bits above are filled with ones.
inline void read_bits_from_buffer_to_uint32(unsigned int const *buffer, int &pos, unsigned int &value,
                                            int const &bits, int const &sign_bits)
{
    int word = pos >> 5;
    int shift = pos & 0x1f;
    int n = 32 - shift > bits ? bits : 32 - shift;
    unsigned int mask = basic_game.bit_masks[(unsigned int)n];
    value = (value & ~mask) | (((mask << shift) & buffer[word]) >> shift);
    if ((unsigned int)n < (unsigned int)bits)
    {
        unsigned int m = basic_game.bit_masks[(unsigned int)(bits - n)];
        unsigned int hi = buffer[word + 1] & m;
        hi <<= n;
        value = (value & ~(m << n)) | hi;
    }
    if (sign_bits > bits && (value >> (bits - 1)) != 0)
        value |= basic_game.bit_masks[sign_bits - bits] << bits;
    pos += bits;
}

class Network_buffer
{
  public:
    // Grows the storage (doubling) until it holds needed bits.
    void ensure_capacity(int const &needed)
    {
        if (needed > capacity_bits_)
        {
            while (needed > capacity_bits_)
                capacity_bits_ += capacity_bits_;
            unsigned char *p = new unsigned char[capacity_bits_ >> 3];
            int bytes = num_bits_ >> 3;
            if (num_bits_ & 7)
                bytes++;
            memcpy(p, ptr_, bytes);
            if (heap_)
                operator delete(heap_);
            heap_ = p;
            ptr_ = p;
        }
    }

    void append_int(int const &value, int const &bits, int const &offset)
    {
        ensure_capacity(num_bits_ + bits);
        unsigned int nbits = bits;
        if (offset != 0)
        {
            unsigned int v = value - offset;
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, v, nbits);
        }
        else
        {
            unsigned int v = value;
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, v, nbits);
        }
        num_bits_ += bits;
    }

    void append_uint(unsigned int const &value, int const &bits, int const &offset)
    {
        ensure_capacity(num_bits_ + bits);
        unsigned int nbits = bits;
        if (offset != 0)
        {
            unsigned int v = value - offset;
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, v, nbits);
        }
        else
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, value, nbits);
        num_bits_ += bits;
    }

    void append_uint16(unsigned short const &value, int const &bits, int const &offset)
    {
        ensure_capacity(num_bits_ + bits);
        unsigned int nbits = bits;
        if (offset != 0)
        {
            unsigned int v = value - offset;
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, v, nbits);
        }
        else
        {
            unsigned int v = value;
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, v, nbits);
        }
        num_bits_ += bits;
    }

    // Variable-length index: 4-bit groups, each followed by a continue bit.
    void append_table_index_adder(int const &value)
    {
        int bits = 5;
        for (unsigned int t = value; t > 15; t >>= 4)
            bits += 5;
        ensure_capacity(num_bits_ + bits);
        unsigned int v = value;
        const unsigned int four = 4;
        const unsigned int one = 1;
        const unsigned int zero = 0;
        bool more = true;
        while (more)
        {
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, v, four);
            v >>= 4;
            if (v != 0)
                append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, one, one);
            else
            {
                append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, zero, one);
                more = false;
            }
        }
        num_bits_ += bits;
    }

    // WBRE_EQUIV _ZN14Network_buffer9read_uintERKiS1_: 1 byte off, lea operands of v + offset swapped
    unsigned int read_uint(int const &bits, int const &offset)
    {
        if (write_bit_ + bits > num_bits_)
            return 0;
        unsigned int v = 0;
        int sign_bits = 0;
        read_bits_from_buffer_to_uint32((unsigned int const *)ptr_, write_bit_, v, bits, sign_bits);
        if (offset != (int)0x80000000)
            v += offset;
        return v;
    }

    unsigned short read_uint16(int const &bits, int const &offset)
    {
        if (write_bit_ + bits > num_bits_)
            return 0;
        unsigned int v = 0;
        int sign_bits = 0;
        read_bits_from_buffer_to_uint32((unsigned int const *)ptr_, write_bit_, v, bits, sign_bits);
        if (offset == 0)
            return v;
        return v + offset;
    }

    // WBRE_EQUIV _ZN14Network_buffer8read_intERKiS1_: the original calls the helper out of line on the
    // INT_MIN path (inline budget of its large network TU exhausted); standalone both calls inline
    int read_int(int const &bits, int const &offset)
    {
        unsigned int v = 0;
        if (write_bit_ + bits > num_bits_)
            return 0;
        if (offset == (int)0x80000000)
        {
            int sign_bits = 32;
            read_bits_from_buffer_to_uint32((unsigned int const *)ptr_, write_bit_, v, bits, sign_bits);
            return v;
        }
        int sign_bits = 0;
        read_bits_from_buffer_to_uint32((unsigned int const *)ptr_, write_bit_, v, bits, sign_bits);
        return v + offset;
    }

    float read_float(int const &bits, float const &min, float const &scale)
    {
        if (write_bit_ + bits > num_bits_)
            return 0;
        unsigned int v = 0;
        int sign_bits = 0;
        read_bits_from_buffer_to_uint32((unsigned int const *)ptr_, write_bit_, v, bits, sign_bits);
        if (bits == 32)
            return *(float *)&v;
        return (float)v * scale + min;
    }

    int f0_;                      // 0x000
    int capacity_bits_;           // 0x004
    unsigned char inline_[0x5e0]; // 0x008
    unsigned char *heap_;         // 0x5e8
    unsigned char *ptr_;          // 0x5f0
    int num_bits_;                // 0x5f8
    int write_bit_;               // 0x5fc
    void *f6_;                    // 0x600
};

#endif
