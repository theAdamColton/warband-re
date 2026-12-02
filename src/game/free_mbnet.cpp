// Free functions: mbnet network initialization stubs.

#include <arpa/inet.h>
#include <netinet/in.h>
#include <string.h>
#include <unistd.h>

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
}
