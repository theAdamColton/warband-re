// Free functions: mbnet network initialization stubs.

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
}
