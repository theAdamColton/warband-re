// Free functions: mbnet host lifecycle.

#include <new>

extern "C"
{
    void mbnet_socket_destroy(int fd);

    void mbnet_host_destroy(void *host)
    {
        mbnet_socket_destroy(*(int *)host);
        operator delete(host);
    }
}
