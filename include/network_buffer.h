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
    int shift = pos & 0x1f;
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

class Network_buffer
{
  public:
    void ensure_capacity(int bits)
    {
        if (num_bits_ + bits > capacity_bits_)
            grow(num_bits_ + bits);
    }

    void grow(int needed)
    {
        {
            int cap = capacity_bits_;
            while (needed > cap)
                cap += cap;
            capacity_bits_ = cap;
            unsigned char *p = new unsigned char[cap >> 3];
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
        ensure_capacity(bits);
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
        ensure_capacity(bits);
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
        ensure_capacity(bits);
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
