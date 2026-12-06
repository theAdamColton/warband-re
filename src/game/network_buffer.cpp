// Out-of-line (global) Network_buffer packet-buffer constructor and position
// helpers. See
// include/network_buffer.h for the class layout and the bit-stream helpers.

#include "../../include/network_buffer.h"

// The manager's field at 0x38: the bit width the packet fields are written with.
struct Network_manager_bits
{
    char pad_0[0x38];
    int field_38_;
};
extern Network_manager_bits network_manager;

// Doubles the storage until it holds `needed` bits, moving it off the inline
// array; inlined into the packet-buffer constructor below.
static inline void network_buffer_grow_for_bits(Network_buffer &buffer, int const &needed)
{
    if (needed <= buffer.capacity_bits_)
        return;
    int capacity = buffer.capacity_bits_;
    while (needed > capacity)
        capacity += capacity;
    buffer.capacity_bits_ = capacity;
    unsigned char *grown = new unsigned char[capacity >> 3];
    int bytes = buffer.num_bits_ >> 3;
    if (buffer.num_bits_ & 7)
        bytes++;
    memcpy(grown, buffer.ptr_, bytes);
    if (buffer.heap_)
        operator delete(buffer.heap_);
    buffer.heap_ = grown;
    buffer.ptr_ = grown;
}

// Builds a packet buffer holding `source`'s payload behind a header: the
// payload byte count (three or four bytes longer, with a flag bit set when a
// port is present), then the port + 1 (only when there is one) and `value`.
// WBRE_EQUIV _ZN14Network_bufferC1ERKS_RKjRKt: same stores, appends, capacity doublings, memcpy lengths
// and calls; only the scheduling differs (ours folds the two header stores into one branch and keeps the
// bit width in a register) plus the dead write_bit_ = 11 store, which GCC drops here
// WBRE_EQUIV _ZN14Network_bufferC2ERKS_RKjRKt: the completing-object alias of the same body as above; identical codegen-only differences
Network_buffer::Network_buffer(Network_buffer const &source, unsigned int const &value,
                               unsigned short const &port)
{
    f0_ = 0;
    unsigned int source_f0 = source.f0_;
    capacity_bits_ = 0x2ee0;
    write_bit_ = 0;
    num_bits_ = 0;
    f6_ = 0;
    heap_ = 0;
    f0_ = source_f0;
    f6_ = source.f6_;
    int source_head_bits = source.num_bits_;
    ptr_ = inline_;
    int bytes = (source_head_bits >> 3) + ((source_head_bits & 7) != 0);
    if (port == 0)
    {
        write_bit_ = 11;
        *(unsigned int *)inline_ = bytes + 3;
        write_bit_ = 12;
        num_bits_ = 12;
        *(unsigned int *)inline_ = (bytes + 3) & ~(basic_game.bit_masks[1] << 11);
    }
    else
    {
        write_bit_ = 11;
        *(unsigned int *)inline_ = bytes + 4;
        write_bit_ = 12;
        num_bits_ = 12;
        *(unsigned int *)inline_ = ((bytes + 4) & ~(basic_game.bit_masks[1] << 11)) | 0x800;
        int bits = network_manager.field_38_;
        network_buffer_grow_for_bits(*this, num_bits_ + bits);
        append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, (unsigned int)port + 1, bits);
        num_bits_ += bits;
    }
    network_buffer_grow_for_bits(*this, num_bits_ + 12);
    append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, value, 12);
    num_bits_ += 12;
    int source_bits = source.num_bits_;
    network_buffer_grow_for_bits(*this, num_bits_ + source_bits);
    memcpy(ptr_ + (num_bits_ >> 3), source.ptr_, (source_bits >> 3) + ((source_bits & 7) != 0));
    num_bits_ += source.num_bits_;
    write_bit_ += source.num_bits_;
}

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
// WBRE_EQUIV _ZN14Network_buffer15append_positionERKiRK7rglVec3S1_RKfS6_: register allocation
// (r13/rbp swap) and scheduling of the quantisation and the three bit writes differ; identical logic
// (the quantised values convert to unsigned int, i.e. a 64-bit cvttss2si, as in the target)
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
        unsigned int x = (unsigned int)((v.x - min) / scale);
        unsigned int y = (unsigned int)((v.y - min) / scale);
        unsigned int z = (unsigned int)((v.z - min) / scale);
        append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, x, bits);
        append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, y, bits);
        append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, z, bits);
    }
    num_bits_ += bits * 3;
}
class MPL_event
{
  public:
    long long f0_;                     // 0x000 id
    unsigned short type;               // 0x008
    char pad_a[2];                     // 0x00a
    int num_bits_;                     // 0x00c write position in bits
    unsigned char data_[0x20c - 0x10]; // 0x010
    int total_bits_;                   // 0x20c
    int int_210_;                      // 0x210
    int int_214_;                      // 0x214
    int flag_218_;                     // 0x218
    int flag_21c_;                     // 0x21c
    double double_220_;                // 0x220
};

struct Packet_contents_rec
{
    unsigned int id;           // 0x000 packet id
    char pad_4[4];             // 0x004
    double timestamp;          // 0x008
    int num_ack_ids;           // 0x010
    int num_table_entries;     // 0x014
    unsigned int ack_ids[250]; // 0x018
};

// WBRE_EQUIV _ZN14Network_buffer12append_eventERK9MPL_eventRKjS4_P19Packet_contents_rec: register
// allocation differs (event/this kept in rbx/rbp swapped) and instruction scheduling of the three
// inlined capacity-growth/bit-write blocks differs slightly; identical reads/writes and appends.
// Appends one event: its 6-bit type, the size-prefixed event payload (relative
// to the event's base value) and its raw bit block, then records its id in the
// packet's ack list.
void Network_buffer::append_event(MPL_event const &event, unsigned int const &a, unsigned int const &b,
                                  Packet_contents_rec *packet)
{
    int needed = num_bits_ + 6;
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
    int six = 6;
    int zero = 0;
    append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, event.type, six);
    num_bits_ += 6;

    unsigned int value = a - event.int_210_;
    unsigned int bits = b;
    needed = num_bits_ + bits;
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
    append_bits_from_uint32_to_buffer((unsigned int *)ptr_, write_bit_, value, bits);
    num_bits_ += bits;

    int total = event.total_bits_;
    needed = num_bits_ + total;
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
    append_bits_to_buffer(ptr_, write_bit_, event.data_, total);
    num_bits_ += total;

    if (packet)
    {
        packet->ack_ids[packet->num_ack_ids] = (unsigned int)event.f0_;
        packet->num_ack_ids++;
    }
}
