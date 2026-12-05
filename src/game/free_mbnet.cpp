// Free functions: mbnet network initialization stubs.

#include <arpa/inet.h>
#include <cerrno>
#include <netdb.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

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
            close(fd);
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
