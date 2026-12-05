// Free functions: mbnet network initialization stubs.

#include <arpa/inet.h>
#include <cerrno>
#include <netdb.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/uio.h>
#include <unistd.h>

#include "../../include/multiplayer_data.h"

struct MBNetAddress
{
    char pad[0x10];
};

extern "C"
{
    void mbnet_deinitialize();
    int mbnet_initialize();
    void mbnet_socket_destroy(int fd);

    void mbnet_deinitialize() {}

    int mbnet_initialize()
    {
        return 0;
    }

    void mbnet_socket_destroy(int fd)
    {
        if (fd != -1)
            close(fd);
    }

    int mbnet_address_get_host_ip(in_addr_t *addr, char *buf, size_t len)
    {
        char *s = inet_ntoa(*reinterpret_cast<struct in_addr *>(addr));
        if (s == nullptr)
            return -1;
        strncpy(buf, s, len);
        return 0;
    }

    int mbnet_address_set_host(struct in_addr *addr, const char *host)
    {
        struct hostent *he = gethostbyname(host);
        if (he == nullptr || he->h_addrtype != AF_INET)
        {
            return -(inet_aton(host, addr) == 0);
        }
        addr->s_addr = *(in_addr_t *)*he->h_addr_list;
        return 0;
    }

    int mbnet_address_get_host(in_addr_t *addr, char *buf, size_t len)
    {
        char in[4];
        *(in_addr_t *)in = *addr;
        struct hostent *he = gethostbyaddr(in, 4, AF_INET);
        if (he == nullptr)
            return mbnet_address_get_host_ip(addr, buf, len);
        strncpy(buf, he->h_name, len);
        return 0;
    }
}

namespace mbnet
{
extern "C" long long socket(int, int, int);
}

int mbnet_socket_create_tcp(const MBNetAddress *)
{
    return (int)mbnet::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
}

struct MBNetAddressInfo
{
    in_addr_t addr;
    unsigned short port;
    char pad[10];
};

extern "C"
{
    // WBRE_EQUIV mbnet_socket_create: codegen-only diffs: target keeps addr in rbp / fd in ebx (ours swaps), sink order of the null test vs the zero stores, and port-then-addr vs addr-then-port store order; bind-result and error paths are equivalent
    int mbnet_socket_create(const MBNetAddressInfo *addr)
    {
        int fd = socket(AF_INET, 2, 0);
        struct sockaddr_in sa;
        memset(&sa, 0, sizeof(sa));
        sa.sin_family = AF_INET;
        if (addr != nullptr)
        {
            sa.sin_family = AF_INET;
            sa.sin_addr.s_addr = addr->addr;
            sa.sin_port = htons(addr->port);
        }
        int res = bind(fd, (struct sockaddr *)&sa, sizeof(sa));
        if (res == -1)
        {
            close(fd);
            return res;
        }
        return fd;
    }

    int mbnet_socket_send(int fd, const MBNetAddressInfo *dest, struct iovec *iov)
    {
        struct msghdr msg;
        struct sockaddr_in sa;
        memset(&msg, 0, sizeof(msg));
        if (dest != nullptr)
        {
            sa.sin_family = AF_INET;
            memset(sa.sin_zero, 0, sizeof(sa.sin_zero));
            sa.sin_port = htons(dest->port);
            msg.msg_name = &sa;
            msg.msg_namelen = sizeof(sa);
            sa.sin_addr.s_addr = dest->addr;
        }
        msg.msg_iov = iov;
        msg.msg_iovlen = 1;
        int n = sendmsg(fd, &msg, MSG_NOSIGNAL);
        return n == -1 ? -(errno != EAGAIN) : n;
    }

    // WBRE_EQUIV mbnet_socket_receive: codegen-only diff: GCC merges the duplicated msg.msg_iov store into the branch predecessor (target keeps per-branch copies), shifting arg-setup order and error-block placement; behavior identical
    int mbnet_socket_receive(int fd, MBNetAddressInfo *src, struct iovec *iov)
    {
        struct msghdr msg;
        struct sockaddr_in sa;
        memset(&msg, 0, sizeof(msg));
        if (src != nullptr)
        {
            msg.msg_iov = iov;
            msg.msg_namelen = sizeof(sa);
            msg.msg_iovlen = 1;
            msg.msg_name = &sa;
            int n = recvmsg(fd, &msg, MSG_NOSIGNAL);
            if (n == -1)
                return -(errno != EAGAIN);
            src->addr = sa.sin_addr.s_addr;
            src->port = ntohs(sa.sin_port);
            return n;
        }
        msg.msg_iov = iov;
        msg.msg_iovlen = 1;
        int n = recvmsg(fd, &msg, MSG_NOSIGNAL);
        if (n == -1)
            return -(errno != EAGAIN);
        return n;
    }
}

// Warband's per-player keepalive/ping pump. The network threads
// (communicate_as_client / communicate_as_server) call it once per tick with
// the host socket; it walks all 250 player slots, folds ping statistics into
// each player record, and emits keepalive/ping packets once their intervals
// expire.

enum TIMER_COMMAND
{
    TIMER_RESET,
    TIMER_START,
    TIMER_STOP,
    TIMER_ADVANCE,
    TIMER_GETABSOLUTETIME,
    TIMER_GETAPPTIME,
    TIMER_GETELAPSEDTIME
};

double DXUtil_Timer(TIMER_COMMAND);

struct Basic_game_view
{
    char pad_[0x7e30];
    int mode; // 0x7e30: 1 = dedicated/listen server; 2/3 = client-ish modes
};

extern Basic_game_view basic_game;

class Network_manager
{
  public:
    char pad_0[0x59]; // 0x000
    char running;     // 0x059: network-thread pump flag
    char pad_5a[0x2fc - 0x5a];
    int total_bytes_sent; // 0x2fc
};

extern Network_manager network_manager;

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

extern "C" void send_ping_packet(int *socket, int *player_no, double *ping_time);

// WBRE_EQUIV mbnet_protocol_send_keep_alives_and_ping: codegen-only diff: GCC lays out the shared dispatch tails and the Network_buffer cleanup/landing pads differently (ours 959B vs target 1034B); call/write/return behaviour identical
extern "C" int mbnet_protocol_send_keep_alives_and_ping(int *socket)
{
    double t = DXUtil_Timer(TIMER_GETAPPTIME);
    for (int i = 0; i < 250; i++)
    {
        char *player = (char *)&multiplayer_data.players[i];
        if (multiplayer_data.players[i].status == 0)
            continue;
        if (i == 0)
        {
            // Host player slot: server-side keepalive path only.
            if (basic_game.mode != 1)
                continue;
            if (*(unsigned char *)(player + 0xf520) != 0)
                goto keepalive_stats;
            if (*(int *)(player + 0x7900) != 0)
                continue;
            goto server_check;
        }
        if (*(unsigned char *)(player + 0xf520) != 0)
            goto keepalive_stats;
        {
            int mode = basic_game.mode;
            if ((unsigned int)(mode - 2) <= 1u)
                goto ping_check;
            if (*(int *)(player + 0x7900) != 0)
                continue;
            if (mode == 1)
                goto server_check;
        }
        goto status_tail;
    keepalive_stats:
        // Fold the pending keepalive interval into the player's ping stats.
        *(unsigned char *)(player + 0xf520) = 0;
        {
            double t2 = DXUtil_Timer(TIMER_GETAPPTIME);
            double delta = t2 - *(double *)(player + 0xf528);
            if (delta > 0.0)
            {
                *(int *)(player + 0xf51c) += 1;
                *(int *)(player + 0xf518) += (int)(delta * 1000.0);
            }
        }
        {
            int mode = basic_game.mode;
            if ((unsigned int)(mode - 2) <= 1u)
                goto ping_check;
            if (*(int *)(player + 0x7900) != 0)
                continue;
            if (mode == 1)
                goto server_check;
        }
        goto status_tail;
    ping_check:
        if (t - 1.0 > *(double *)(player + 0xf528))
        {
            send_ping_packet(socket, &i, &t);
            continue;
        }
        if (*(int *)(player + 0x7900) != 0)
            continue;
    status_tail:
        if (i == 0)
            continue;
        if (multiplayer_data.players[i].status == 2)
            goto keepalive_check;
        continue;
    server_check:
        if (multiplayer_data.field_54 != 0)
            continue;
        if (network_manager.running == 0)
            continue;
        if (multiplayer_data.local_player_slot < 1)
            continue;
        if (i != 0)
            continue;
    keepalive_check:
        if (t - 0.5 > *(double *)(player + 0xf4d8))
        {
            bool send_failed = false;
            {
                Network_buffer tpl;
                tpl.f0_ = 0;
                tpl.capacity_bits_ = 0x2ee0;
                tpl.data_ = 0;
                tpl.ptr_ = tpl.inline_;
                tpl.f6_ = 0;
                *(unsigned int *)tpl.inline_ = 0;
                tpl.write_bit_ = 0x10;
                tpl.num_bits_ = 0x10;
                Network_buffer buf(tpl, *(unsigned int *)(player + 0x54), *(unsigned short *)(player + 0x50));
                struct iovec iov;
                iov.iov_base = buf.ptr_;
                int bits = buf.num_bits_;
                iov.iov_len = (bits >> 3) + ((bits & 7) != 0);
                int res = mbnet_socket_send(*socket, (MBNetAddressInfo *)(player + 0x58), &iov);
                if (res < 0)
                    send_failed = true;
                else
                {
                    network_manager.total_bytes_sent += iov.iov_len;
                    *(int *)(player + 0xf55c) += iov.iov_len;
                    *(double *)(player + 0xf4d8) = t;
                }
            }
            if (send_failed)
                return -1;
        }
        continue;
    }
    return 0;
}
