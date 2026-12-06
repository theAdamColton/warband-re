// Network_buffer: a growable bit stream (0x608 bytes). Bits are written into
// 32-bit words at write_bit_; num_bits_ is the total payload size and
// capacity_bits_ the allocated size. The storage starts as the inline array
// and moves to a heap block (owned through heap_) when it outgrows it.

#ifndef WBRE_NETWORK_BUFFER_H
#define WBRE_NETWORK_BUFFER_H

#include <cmath>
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

// Reads `bits` bits out of the byte stream `src` (starting at bit position
// pos, which advances) and writes them into the bit stream `dst`, starting at
// bit 0. When sign_bits runs past bits and the last bit written is set, the
// bits above are filled with ones.
// WBRE_EQUIV _Z21read_bits_from_bufferPKhRiPvRKiS4_: identical algorithm; GCC 5.4 needs one more callee
// register (r15) for the mask shift, reloads pos through a scratch instead of reusing the count register
// and picks the opposite branch polarity on the two loop conditions (register/scheduling only).
inline void read_bits_from_buffer(unsigned char const *src, int &pos, void *dst, int const &bits,
                                  int const &sign_bits)
{
    int read = 0;
    int byte = 10000;
    if (bits > 0)
    {
        do
        {
            int count = 8 - (pos & 7);
            int avail = 8 - (read & 7);
            if (count > avail)
                count = avail;
            if (count > bits - read)
                count = bits - read;
            byte = read >> 3;
            unsigned int mask = basic_game.bit_masks[(unsigned int)count];
            unsigned int s = (src[pos >> 3] & (mask << (pos & 7))) >> (pos & 7);
            unsigned char *d = ((unsigned char *)dst) + byte;
            *d = (~(unsigned char)(mask << (read & 7)) & *d) | (unsigned char)(s << (read & 7));
            pos += count;
            read += count;
        } while (read < bits);
    }
    if (read < sign_bits && (((unsigned char *)dst)[byte] >> ((read - 1) & 7)) != 0)
    {
        do
        {
            int count = 8 - (read & 7);
            if (count > sign_bits - read)
                count = sign_bits - read;
            ((unsigned char *)dst)[read >> 3] |=
                (unsigned char)(basic_game.bit_masks[(unsigned int)count] << (read & 7));
            read += count;
        } while (read < sign_bits);
    }
}

class Network_buffer;
class MPL_event;
struct Packet_contents_rec;
static __attribute__((noinline)) void network_buffer_ensure_capacity(Network_buffer &buffer,
                                                                     int const &needed);
// Appends `bits` bits taken from the low end of the `data` byte block at bit
// position pos. Byte-aligned payloads are copied whole; otherwise the bits are
// shifted into place one sub-byte run at a time.
// WBRE_EQUIV _Z21append_bits_to_bufferPhRiPKvi: identical bit-copy algorithm, but GCC keeps the run count
// in a different register (r9 vs r13/edx copies), folds the mask load into the shift operands differently
// and makes the memcpy length branchless (cmp/sbb) where the target branches; state updates are the same
inline void append_bits_to_buffer(unsigned char *buffer, int &pos, void const *data, int bits)
{
    if (pos & 7)
    {
        if (bits > 0)
        {
            int read = 0;
            int remaining = bits;
            do
            {
                unsigned int dst_bit = pos & 7;
                unsigned int src_bit = read & 7;
                unsigned int count = 8 - dst_bit;
                if ((int)count > remaining)
                    count = remaining;
                unsigned int src_avail = 8 - src_bit;
                if (count > src_avail)
                    count = src_avail;
                unsigned char *dst = buffer + (pos >> 3);
                unsigned char src = ((unsigned char const *)data)[read >> 3];
                *dst =
                    (~(unsigned char)(basic_game.bit_masks[count] << dst_bit) & *dst) |
                    (unsigned char)(((src & (basic_game.bit_masks[count] << src_bit)) >> src_bit) << dst_bit);
                read += count;
                pos += count;
                remaining -= count;
            } while (remaining > 0);
        }
    }
    else
    {
        int n = bits >> 3;
        if (bits & 7)
            n++;
        memcpy(buffer + (pos >> 3), data, n);
        pos += bits;
    }
}

class Network_buffer
{
  public:
    // Out of line (global); defined in src/game/network_buffer.cpp. Builds a
    // packet buffer out of `source`: a header word, then the port and the
    // value, then the source's payload.
    Network_buffer(Network_buffer const &source, unsigned int const &value, unsigned short const &port);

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

    // Writes a length-prefixed string: the whole string when it is shorter
    // than max_length, otherwise max_length - 1 characters of it.
    // WBRE_EQUIV _ZN14Network_buffer13append_stringERK9rglStringRKi: branch polarity only
    // (the capacity/needed test is emitted as cmp reg,mem; jg instead of cmp mem,reg; jl)
    void append_string(rglString const &s, int const &max_length)
    {
        if (s.get_length() < max_length)
        {
            int sixteen;
            int needed;
            unsigned short length = (unsigned short)s.get_length();
            needed = 0;
            sixteen = 16;
            append_uint16(length, sixteen, needed);
            int bits = s.get_length() * 8;
            needed = num_bits_ + bits;
            if (capacity_bits_ < needed)
                network_buffer_ensure_capacity(*this, needed);
            append_bits_to_buffer(ptr_, write_bit_, s.char_p(), bits);
            num_bits_ += bits;
        }
        else
        {
            rglString sub = s.get_substring(0, max_length - 1);
            int sixteen;
            int needed;
            unsigned short length = (unsigned short)sub.get_length();
            needed = 0;
            sixteen = 16;
            append_uint16(length, sixteen, needed);
            int bits = sub.get_length() * 8;
            needed = num_bits_ + bits;
            if (needed > capacity_bits_)
                network_buffer_ensure_capacity(*this, needed);
            append_bits_to_buffer(ptr_, write_bit_, sub.char_p(), bits);
            num_bits_ += bits;
        }
    }

    __attribute__((noinline)) void append_uint16(unsigned short const &value, int const &bits,
                                                 int const &offset);

    // Out of line (global); defined in src/game/network_buffer.cpp.
    void append_event(MPL_event const &event, unsigned int const &a, unsigned int const &b,
                      Packet_contents_rec *packet);

    // Out of line (global); defined in src/game/network_buffer.cpp.
    rglVec3 read_position(int const &unused, int const &bits, float const &min, float const &scale);
    void append_position(int const &unused, rglVec3 const &v, int const &bits, float const &min,
                         float const &scale);

    // WBRE_EQUIV _ZN14Network_buffer13append_uint64ERKyRKi: compiler codegen only (register
    // allocation differs: value/mask/ptr kept in different callee-saved registers, plus
    // scheduling of the min-count selection), logic identical
    void append_uint64(unsigned long long const &value, int const &bits)
    {
        int total = num_bits_ + bits;
        if (total > capacity_bits_)
            network_buffer_ensure_capacity(*this, total);
        unsigned char *ptr = ptr_;
        if ((write_bit_ & 7) != 0)
        {
            if (bits > 0)
            {
                int read = 0;
                int remaining = bits;
                do
                {
                    unsigned int dst_bit = write_bit_ & 7;
                    unsigned int src_bit = read & 7;
                    unsigned int count = 8 - dst_bit;
                    if ((int)count > remaining)
                        count = remaining;
                    unsigned int src_avail = 8 - src_bit;
                    if (count > src_avail)
                        count = src_avail;
                    unsigned char *dst = ptr + (write_bit_ >> 3);
                    unsigned char src = ((unsigned char *)&value)[read >> 3];
                    *dst = (~(unsigned char)(basic_game.bit_masks[count] << dst_bit) & *dst) |
                           (unsigned char)(((src & (basic_game.bit_masks[count] << src_bit)) >> src_bit)
                                           << dst_bit);
                    read += count;
                    write_bit_ += count;
                    remaining -= count;
                } while (remaining > 0);
            }
        }
        else
        {
            int n = bits >> 3;
            if ((bits & 7) != 0)
                n++;
            memcpy(ptr + (write_bit_ >> 3), &value, n);
            write_bit_ += bits;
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

    // WBRE_EQUIV _ZN14Network_buffer11read_uint64ERKi: compiler codegen only (register allocation,
    // instruction scheduling, branch polarity, and the inlined bit-copy helper's layout)
    unsigned long long read_uint64(int const &bits)
    {
        unsigned long long v = 0;
        if (write_bit_ + bits <= num_bits_)
        {
            int n_bits = bits;
            int read = 0;
            int byte = 10000;
            if (n_bits > 0)
            {
                do
                {
                    unsigned int dst_bit = read & 7;
                    unsigned int src_avail = 8 - (write_bit_ & 7);
                    unsigned int dst_avail = 8 - dst_bit;
                    byte = read >> 3;
                    if ((int)dst_avail < (int)src_avail)
                        src_avail = dst_avail;
                    unsigned int count = n_bits - read;
                    if ((int)src_avail <= (int)(n_bits - read))
                        count = src_avail;
                    read += count;
                    unsigned char *dst = (unsigned char *)&v + byte;
                    *dst = (~(unsigned char)(basic_game.bit_masks[count] << dst_bit) & *dst) |
                           (unsigned char)((((unsigned int)ptr_[write_bit_ >> 3] &
                                             (basic_game.bit_masks[count] << (write_bit_ & 7))) >>
                                            (write_bit_ & 7))
                                           << dst_bit);
                    write_bit_ += count;
                    n_bits = bits;
                } while (read < n_bits);
            }
            int sign_bits = 0;
            if (read < sign_bits && ((int)(unsigned int)((unsigned char *)&v)[byte] >> ((read - 1) & 7)) != 0)
            {
                do
                {
                    unsigned int dst_avail = 8 - (read & 7);
                    unsigned int count = sign_bits - read;
                    if ((int)dst_avail <= (int)(sign_bits - read))
                        count = dst_avail;
                    unsigned char *dst = (unsigned char *)&v + (read >> 3);
                    *dst = *dst | (unsigned char)(basic_game.bit_masks[count] << (read & 7));
                    read += count;
                    n_bits = sign_bits;
                } while (read < n_bits);
            }
        }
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

    // WBRE_EQUIV _ZN14Network_buffer17read_matrix_frameERKiRKfS3_S1_S3_S3_: the original TU's inline
    // budget leaves the two bit-read helpers as out-of-line calls, while this standalone header TU
    // inlines them; register allocation and frame layout differ, identical reads/conversion.
    // Reads a full matrix frame: the origin first (three quantised values, or
    // a raw 128-bit block), then the orientation as a quaternion (four
    // quantised values, or a raw 128-bit block), converted into the basis.
    rglMatrix_frame read_matrix_frame(int const &bits0, float const &min0, float const &scale0,
                                      int const &bits1, float const &min1, float const &scale1)
    {
        rglMatrix_frame frame;
        rglQuat q;
        if (bits0 * 3 + bits1 * 4 + write_bit_ <= num_bits_)
        {
            if (bits0 == 32)
            {
                int raw = 0x80;
                int zero = 0;
                read_bits_from_buffer(ptr_, write_bit_, &frame.o, raw, zero);
            }
            else
            {
                unsigned int x = 0;
                unsigned int y = 0;
                unsigned int z = 0;
                int sign_bits = 0;
                read_bits_from_buffer_to_uint32((unsigned int const *)ptr_, write_bit_, x, bits0, sign_bits);
                read_bits_from_buffer_to_uint32((unsigned int const *)ptr_, write_bit_, y, bits0, sign_bits);
                read_bits_from_buffer_to_uint32((unsigned int const *)ptr_, write_bit_, z, bits0, sign_bits);
                frame.o.w = 0.0f;
                frame.o.y = (float)y * scale0 + min0;
                frame.o.z = (float)z * scale0 + min0;
                frame.o.x = (float)x * scale0 + min0;
            }
            if (bits1 == 32)
            {
                int raw = 0x80;
                int zero = 0;
                read_bits_from_buffer(ptr_, write_bit_, &q, raw, zero);
            }
            else
            {
                unsigned int w = 0;
                unsigned int x = 0;
                unsigned int y = 0;
                unsigned int z = 0;
                int sign_bits = 0;
                read_bits_from_buffer_to_uint32((unsigned int const *)ptr_, write_bit_, w, bits1, sign_bits);
                read_bits_from_buffer_to_uint32((unsigned int const *)ptr_, write_bit_, x, bits1, sign_bits);
                read_bits_from_buffer_to_uint32((unsigned int const *)ptr_, write_bit_, y, bits1, sign_bits);
                read_bits_from_buffer_to_uint32((unsigned int const *)ptr_, write_bit_, z, bits1, sign_bits);
                q.w = (float)w * scale1 + min1;
                q.x = (float)x * scale1 + min1;
                q.y = (float)y * scale1 + min1;
                q.z = (float)z * scale1 + min1;
            }
        }
        float qw = q.w;
        float qx = q.x;
        float qy = q.y;
        float qz = q.z;
        frame.rot_s.x = 1.0f - (2.0f * qy * qy + 2.0f * qz * qz);
        frame.rot_s.y = 2.0f * qy * qx + 2.0f * qw * qz;
        frame.rot_s.z = 2.0f * qx * qz - 2.0f * qw * qy;
        frame.rot_f.x = 2.0f * qy * qx - 2.0f * qw * qz;
        frame.rot_f.y = 1.0f - (2.0f * qz * qz + 2.0f * qx * qx);
        frame.rot_f.z = 2.0f * qy * qz + 2.0f * qw * qx;
        frame.rot_u.x = 2.0f * qx * qz + 2.0f * qw * qy;
        frame.rot_u.y = 2.0f * qy * qz - 2.0f * qw * qx;
        frame.rot_u.z = 1.0f - (2.0f * qx * qx + 2.0f * qy * qy);
        return frame;
    }

    // Reads three component values (three `bits`-wide fields); at 32 bits the
    // whole 96-bit raw block is copied instead. Each component is scaled and
    // offset on the way out; the w component is zero (except on the raw path,
    // where it stays untouched).
    // WBRE_EQUIV _ZN14Network_buffer9read_vec3ERKiRKfS3_: the original keeps the bits==32 path's call to
    // read_bits_from_buffer out of line (inline-cost boundary) while ours inlines it; register allocation
    // and frame layout differ as well; identical logic
    rglVec3 read_vec3(int const &bits, float const &min, float const &scale)
    {
        if (write_bit_ + bits * 3 > num_bits_)
        {
            rglVec3 v;
            v.x = 0.0f;
            v.y = 0.0f;
            v.z = 0.0f;
            v.w = 0.0f;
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

    // The inverse of read_vec3: at 32 bits the whole 16-byte block is copied
    // raw (only its first 12 bytes matter); otherwise each component is
    // quantised to (value - min) / scale and appended as `bits` bits.
    // WBRE_EQUIV _ZN14Network_buffer11append_vec3ERK7rglVec3RKiRKfS6_: register allocation (r12/rbp swap,
    // component registers) and scheduling of the quantisation differ; identical logic (the quantised
    // values convert to unsigned int, i.e. a 64-bit cvttss2si, as in the target)
    void append_vec3(rglVec3 const &v, int const &bits, float const &min, float const &scale)
    {
        ensure_capacity(num_bits_ + bits * 3);
        if (bits == 32)
        {
            append_bits_to_buffer(ptr_, write_bit_, &v, 0x60);
        }
        else
        {
            unsigned int x = (unsigned int)((v.x - min) / scale);
            unsigned int y = (unsigned int)((v.y - min) / scale);
            unsigned int z = (unsigned int)((v.z - min) / scale);
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, x, bits);
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, y, bits);
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, z, bits);
        }
        num_bits_ += bits * 3;
    }

    // Appends one float: at 32 bits its raw IEEE pattern, otherwise it is
    // quantised to (value - min) / scale, rounded, and appended as `bits` bits.
    // WBRE_EQUIV _ZN14Network_buffer12append_floatERKfRKiS1_S1_: same values and bit writes, but our TU folds
    // append_bits_from_uint32_to_buffer into both call sites where the target makes a real (weak) call, and
    // keeps the round-up as a cmov; identical logic
    void append_float(float const &value, int const &bits, float const &min, float const &scale)
    {
        int total = num_bits_ + bits;
        if (total > capacity_bits_)
            network_buffer_ensure_capacity(*this, total);
        if (bits == 32)
        {
            unsigned int const &v = *(unsigned int const *)&value;
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, v, bits);
        }
        else
        {
            float x = (value - min) / scale;
            float floored = floorf(x);
            int v = (int)floored;
            if (!(x - floored <= 0.5f))
                v++;
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, (unsigned int const &)v,
                                              bits);
        }
        num_bits_ += bits;
    }

    // Appends a matrix frame: the origin, then the orientation quaternion.
    // The quaternion is derived from the basis by the usual trace-based
    // conversion (or, when the trace is not positive, from the largest
    // diagonal). At 32 bits the origin/orientation are copied as raw blocks
    // (96/128 bits); otherwise each component is quantised to
    // (value - min) / scale and appended as `bits` bits.
    // WBRE_EQUIV _ZN14Network_buffer19append_matrix_frameERK15rglMatrix_frameRKiRKfS6_S4_S6_S6_: our TU inlines the weak
    // append_bits_from_uint32_to_buffer/append_bits_to_buffer helpers at all call sites where the target keeps real
    // (weak) calls, and picks different registers/frame layout; identical logic
    void append_matrix_frame(rglMatrix_frame const &frame, int const &bits0, float const &min0,
                             float const &scale0, int const &bits1, float const &min1, float const &scale1)
    {
        int needed = num_bits_ + bits0 * 3 + bits1 * 4;
        if (needed > capacity_bits_)
            network_buffer_ensure_capacity(*this, needed);
        float const *m = (float const *)&frame;
        float q[4];
        float trace = frame.rot_s.x + frame.rot_f.y + frame.rot_u.z;
        if (trace > 0.0f)
        {
            float L = sqrtf(trace + 1.0f);
            float k = 0.5f / L;
            q[0] = L * 0.5f;
            q[1] = (frame.rot_f.z - frame.rot_u.y) * k;
            q[2] = (frame.rot_u.x - frame.rot_s.z) * k;
            q[3] = (frame.rot_s.y - frame.rot_f.x) * k;
        }
        else
        {
            int const next[3] = {1, 2, 0};
            int i = (frame.rot_f.y > frame.rot_s.x);
            if (frame.rot_u.z > m[5 * i])
                i = 2;
            int j = next[i];
            int k2 = next[j];
            float L = sqrtf(1.0f + m[5 * i] - m[5 * j] - m[5 * k2]);
            float a[4];
            a[i] = L * 0.5f;
            float kk = (L != 0.0f) ? 0.5f / L : 0.0f;
            a[3] = (m[4 * j + k2] - m[j + 4 * k2]) * kk;
            a[j] = (m[j + 4 * i] + m[i + 4 * j]) * kk;
            a[k2] = (m[4 * i + k2] + m[i + 4 * k2]) * kk;
            q[0] = a[3];
            q[1] = a[0];
            q[2] = a[1];
            q[3] = a[2];
        }
        if (bits0 == 32)
        {
            append_bits_to_buffer(ptr_, write_bit_, &frame.o, 0x60);
        }
        else
        {
            unsigned int x = (unsigned int)((frame.o.x - min0) / scale0);
            unsigned int y = (unsigned int)((frame.o.y - min0) / scale0);
            unsigned int z = (unsigned int)((frame.o.z - min0) / scale0);
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, x, bits0);
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, y, bits0);
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, z, bits0);
        }
        if (bits1 == 32)
        {
            append_bits_to_buffer(ptr_, write_bit_, q, 0x80);
        }
        else
        {
            unsigned int w = (unsigned int)((q[0] - min1) / scale1);
            unsigned int x = (unsigned int)((q[1] - min1) / scale1);
            unsigned int y = (unsigned int)((q[2] - min1) / scale1);
            unsigned int z = (unsigned int)((q[3] - min1) / scale1);
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, w, bits1);
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, x, bits1);
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, y, bits1);
            append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, z, bits1);
        }
        num_bits_ += bits0 * 3 + bits1 * 4;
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

inline void Network_buffer::append_uint16(unsigned short const &value, int const &bits, int const &offset)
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

// Grows the storage (doubling) until it holds needed bits; called out of line
// on the cold path of the appenders.
static __attribute__((noinline)) void network_buffer_ensure_capacity(Network_buffer &buffer,
                                                                     int const &needed)
{
    int capacity = buffer.capacity_bits_;
    while (needed > capacity)
    {
        capacity += capacity;
        buffer.capacity_bits_ = capacity;
    }
    unsigned char *p = new unsigned char[capacity >> 3];
    int bytes = buffer.num_bits_ >> 3;
    if (buffer.num_bits_ & 7)
        bytes++;
    memcpy(p, buffer.ptr_, bytes);
    if (buffer.heap_)
        operator delete(buffer.heap_);
    buffer.heap_ = p;
    buffer.ptr_ = p;
}

#endif
