// Free functions: socket option helpers (mbnet).

#include <fcntl.h>
#include <sys/socket.h>

extern "C"
{
    int mbnet_socket_set_option(int fd, unsigned int option, int value)
    {
        int result;
        switch (option)
        {
        case 1:
        {
            int flags = fcntl(fd, F_GETFL);
            result = fcntl(fd, F_SETFL, flags | 0x800);
            break;
        }
        case 2:
            result = setsockopt(fd, 1, 6, &value, sizeof(value));
            break;
        case 3:
            result = setsockopt(fd, 1, 8, &value, sizeof(value));
            break;
        case 4:
            result = setsockopt(fd, 1, 7, &value, sizeof(value));
            break;
        default:
            return -1;
        }
        return -(result == -1);
    }
}
