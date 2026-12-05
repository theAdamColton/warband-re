// Free functions: mbnet host lifecycle.

#include <new>

struct MBNetHostEndpoint
{
    unsigned int addr;   // 0x0
    unsigned short port; // 0x4
    char pad[2];         // 0x6
};

struct MBNetHost
{
    int fd;                  // 0x000
    MBNetHostEndpoint addr;  // 0x004
    int field_c;             // 0x00c
    unsigned short field_10; // 0x010
    char pad[0x1006];        // 0x012
    unsigned long long tail; // 0x1018
};

extern "C"
{
    void mbnet_socket_destroy(int fd);
    int mbnet_socket_create(const MBNetHostEndpoint *addr);
    void mbnet_socket_set_option(int fd, int option, int value);

    void mbnet_host_destroy(void *host)
    {
        mbnet_socket_destroy(*(int *)host);
        operator delete(host);
    }

    // WBRE_WIP mbnet_host_create: codegen-only diffs: GCC schedules the first set_option arg setup in reverse order (edx/esi before edi) and merges the two epilogues with a jmp instead of duplicating pop/ret in the failure block [demoted seed=0x30d0c8b4e4f8344b: insufficient coverage: only 1/6 target blocks executed]
    void *mbnet_host_create(const MBNetHostEndpoint *addr)
    {
        MBNetHost *host = new MBNetHost;
        int fd = mbnet_socket_create(addr);
        host->fd = fd;
        if (fd == -1)
        {
            delete host;
            return nullptr;
        }
        mbnet_socket_set_option(host->fd, 1, 1);
        mbnet_socket_set_option(host->fd, 2, 1);
        mbnet_socket_set_option(host->fd, 3, 0x40000);
        mbnet_socket_set_option(host->fd, 4, 0x40000);
        if (addr != nullptr)
            host->addr = *addr;
        host->field_c = 0;
        host->tail = 0;
        host->field_10 = 0;
        return host;
    }
}
