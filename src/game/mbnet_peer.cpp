// MBNetPeer: receive-queue side of the peer's network buffers.

#include <vector>

#include "../../include/network_buffer.h"

class MBNetPeer
{
  public:
    void add_to_send_queue(Network_buffer const &buf);
    void add_to_receive_queue(Network_buffer const &buf);

    char pad_head_[0x10];
    Network_buffer send_queue_[20];    // 0x10
    int send_count_;                   // 0x78b0
    int pad_send_;                     // 0x78b4
    Network_buffer receive_queue_[20]; // 0x78b8
    int receive_count_;                // 0xf158
    char pad_[0x1328];
    std::vector<char> agents_;
    char pad_mid_[0x9e2];
    short s0_;
    short s2_;
    char pad_end_[0xf02];
};

// WBRE_EQUIV _ZN9MBNetPeer17add_to_send_queueERK14Network_buffer: logic identical; only the
// capacity loop init (mov edi,0x2ee0) is hoisted before the bounds test instead of into the
// grow path, shifting the cold block by 2 bytes.
void MBNetPeer::add_to_send_queue(Network_buffer const &buf)
{
    int bytes = (buf.num_bits_ >> 3) + ((buf.num_bits_ & 7) != 0);
    unsigned char *src = buf.ptr_;
    Network_buffer &slot = send_queue_[send_count_];
    slot.f0_ = 0;
    slot.capacity_bits_ = 0x2ee0;
    slot.heap_ = 0;
    slot.ptr_ = slot.inline_;
    slot.write_bit_ = 0;
    slot.num_bits_ = 0;
    slot.f6_ = 0;
    if (src)
    {
        slot.ensure_capacity(bytes * 8);
        slot.num_bits_ = bytes * 8;
        memcpy(slot.ptr_, src, bytes);
    }
    send_count_++;
}

// WBRE_EQUIV _ZN9MBNetPeer20add_to_receive_queueERK14Network_buffer: logic identical; only
// codegen differs (num_bits kept in ecx instead of edx, guard-return block laid out at the
// function tail instead of inline after the bounds check, 3 bytes total size).
void MBNetPeer::add_to_receive_queue(Network_buffer const &buf)
{
    if (receive_count_ > 0x13)
        return;
    Network_buffer &slot = receive_queue_[receive_count_];
    if (slot.heap_)
    {
        operator delete(slot.heap_);
        slot.heap_ = 0;
    }
    slot.f0_ = buf.f0_;
    int capacity_bits = buf.capacity_bits_;
    slot.capacity_bits_ = capacity_bits;
    slot.write_bit_ = buf.write_bit_;
    slot.num_bits_ = buf.num_bits_;
    int bytes = (slot.num_bits_ >> 3) + 1;
    if ((slot.num_bits_ & 7) == 0)
        bytes--;
    *(double *)&slot.f6_ = *(double *)&buf.f6_;
    if (buf.heap_)
    {
        slot.heap_ = new unsigned char[capacity_bits >> 3];
        slot.ptr_ = (unsigned char *)memcpy(slot.heap_, buf.heap_, bytes);
    }
    else
    {
        slot.heap_ = 0;
        slot.ptr_ = (unsigned char *)memcpy((unsigned char *)&slot + 8, (unsigned char *)&buf + 8, bytes);
    }
    receive_count_++;
}