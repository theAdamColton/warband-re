// MBNetPeer: receive-queue side of the peer's network buffers.

#include <vector>

#include "../../include/network_buffer.h"

class MBNetPeer
{
  public:
    void add_to_send_queue(Network_buffer const &buf);
    void add_to_receive_queue(Network_buffer const &buf);

    char pad_head_[0x78b8];
    Network_buffer receive_queue_[20]; // 0x78b8
    int receive_count_;                // 0xf158
    char pad_[0x1328];
    std::vector<char> agents_;
    char pad_mid_[0x9e2];
    short s0_;
    short s2_;
    char pad_end_[0xf02];
};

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