// MPL_event: a multiplayer event, a bit stream (write position in bits at
// 0xc, payload at 0x10, total bits at 0x20c) that serialised Network_buffers
// are folded into.

#include <cstring>

// Global game state; only the low-bit mask table ((1 << n) - 1) is used here.
class Basic_game
{
  public:
    char pad_0[0x7e34];
    unsigned int bit_masks[33]; // 0x7e34
};
extern Basic_game basic_game;

class Network_buffer
{
  public:
    char pad_0[0x5f0];
    unsigned char *ptr_; // 0x5f0 data
    int num_bits_;       // 0x5f8
};

class Network_manager;
extern Network_manager network_manager;

class MPL_event
{
  public:
    MPL_event();
    void append_buffer(Network_buffer const &buffer);

    long long f0_;                     // 0x0 id
    unsigned short type;               // 0x8
    char pad_a[2];                     // 0xa
    int num_bits_;                     // 0xc write position in bits
    unsigned char data_[0x20c - 0x10]; // 0x10
    int total_bits_;                   // 0x20c
    int int_210_;                      // 0x210
    int int_214_;                      // 0x214
    int flag_218_;                     // 0x218
    int flag_21c_;                     // 0x21c
    double double_220_;                // 0x220
};

MPL_event::MPL_event()
{
    unsigned long long id = *(unsigned int *)((char *)&network_manager + 0x2f8);
    total_bits_ = 0;
    num_bits_ = 0;
    int_210_ = 0;
    double_220_ = -1.0;
    int_214_ = 0;
    flag_218_ = 0;
    flag_21c_ = 0;
    f0_ = id;
    *(unsigned int *)((char *)&network_manager + 0x2f8) = (unsigned int)id + 1;
}

// WBRE_EQUIV _ZN9MPL_event13append_bufferERK14Network_buffer: register swap only (source byte
// in edi and the shifted mask in r8d in the original, the reverse here)
void MPL_event::append_buffer(Network_buffer const &buffer)
{
    int bits = buffer.num_bits_;
    const unsigned char *src = buffer.ptr_;
    unsigned char *data = data_;
    if ((num_bits_ & 7) == 0)
    {
        int bytes = (bits & 7) == 0 ? bits >> 3 : (bits >> 3) + 1;
        memcpy(data + (num_bits_ >> 3), src, bytes);
        num_bits_ += bits;
    }
    else
    {
        int src_pos = 0;
        while (bits > 0)
        {
            int dst_off = num_bits_ & 7;
            int src_off = src_pos & 7;
            int avail = 8 - dst_off;
            if (avail > bits)
                avail = bits;
            unsigned int n = avail;
            if (n > (unsigned int)(8 - src_off))
                n = 8 - src_off;
            bits -= n;
            unsigned int mask = basic_game.bit_masks[n];
            unsigned int v = ((mask << src_off) & src[src_pos >> 3]) >> src_off;
            src_pos += n;
            data[num_bits_ >> 3] = (~(mask << dst_off) & data[num_bits_ >> 3]) | (v << dst_off);
            num_bits_ += n;
        }
    }
    total_bits_ += buffer.num_bits_;
}
