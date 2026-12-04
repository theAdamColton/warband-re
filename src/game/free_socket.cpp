// Free functions: socket option helpers (mbnet).

#include <fcntl.h>
#include <sys/socket.h>

extern "C"
{
    // WBRE_EQUIV mbnet_socket_set_option: same option tests, same fcntl/setsockopt calls, same
    // raw option numbers the original passes (6/8/7) and the same -(result == -1) result check;
    // only codegen shape differs (see the note above the equivalence run in tools/gate.py).
    int mbnet_socket_set_option(int fd, int option, int value)
    {
        int result;
        if (option == 2)
            result = setsockopt(fd, 1, 6, &value, sizeof(value));
        else if (option < 3)
        {
            if (option != 1)
                return -1;
            int flags = fcntl(fd, F_GETFL);
            result = fcntl(fd, F_SETFL, flags | 0x800);
        }
        else if (option == 3)
            result = setsockopt(fd, 1, 8, &value, sizeof(value));
        else if (option == 4)
            result = setsockopt(fd, 1, 7, &value, sizeof(value));
        else
            return -1;
        return -(result == -1);
    }
}
