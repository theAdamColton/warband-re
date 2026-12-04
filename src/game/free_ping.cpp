// Free functions: ping statistics reporting.

#include <sys/uio.h>

#include "../../include/multiplayer_data.h"

class Network_manager
{
  public:
    char pad_0[0x2fc];    // 0x000
    int total_bytes_sent; // 0x2fc
};

extern Network_manager network_manager;

struct MBNetAddressInfo
{
    unsigned int addr;
    unsigned short port;
    char pad[10];
};

class Network_buffer
{
  public:
    Network_buffer() {}
    Network_buffer(Network_buffer const &, unsigned int const &, unsigned short const &);
    ~Network_buffer()
    {
        if (data_)
            operator delete(data_);
    }

    int f0_;            // 0x000
    int capacity_bits_; // 0x004
    unsigned char inline_[0x5e0];
    void *data_;         // 0x5e8
    unsigned char *ptr_; // 0x5f0
    int num_bits_;       // 0x5f8
    int write_bit_;      // 0x5fc
    void *f6_;           // 0x600
};

extern "C" int mbnet_socket_send(int fd, const MBNetAddressInfo *dest, struct iovec *iov);

// WBRE_EQUIV send_ping_packet: codegen-only diffs: the target keeps idx in rbx and rematerializes
// idx*0x103c8 for the dest address (imul + 32S-reloc add) while ours CSEs the player base into a
// callee-saved register (lea + small displacement), plus parameter register mapping (r12/r13/rbp)
// and scheduling of the post-send stat stores; semantics identical
extern "C" void send_ping_packet(int *socket, int *player_no, double *ping_time)
{
    int idx = *player_no;
    Network_buffer tpl;
    tpl.f0_ = 0;
    tpl.capacity_bits_ = 0x2ee0;
    tpl.data_ = 0;
    tpl.ptr_ = tpl.inline_;
    tpl.f6_ = 0;
    *(unsigned int *)tpl.inline_ = 0x10000;
    tpl.write_bit_ = 17;
    tpl.num_bits_ = 17;
    Network_buffer buf(tpl, *(unsigned int *)((char *)&multiplayer_data.players[idx] + 0x54),
                       *(unsigned short *)((char *)&multiplayer_data.players[idx] + 0x50));
    struct iovec iov;
    iov.iov_base = buf.ptr_;
    int bits = buf.num_bits_;
    iov.iov_len = (bits >> 3) + ((bits & 7) != 0);
    int res =
        mbnet_socket_send(*socket, (MBNetAddressInfo *)((char *)&multiplayer_data.players[idx] + 0x58), &iov);
    if (res >= 0)
    {
        network_manager.total_bytes_sent += iov.iov_len;
        *(int *)((char *)&multiplayer_data.players[*player_no] + 0xf55c) += iov.iov_len;
        *(double *)((char *)&multiplayer_data.players[*player_no] + 0xf4d8) = *ping_time;
        *(double *)((char *)&multiplayer_data.players[*player_no] + 0xf528) = *ping_time;
    }
}