// Free functions: mbnet network initialization stubs.

#include <arpa/inet.h>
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

int mbnet_socket_create_tcp(const MBNetAddress *);
