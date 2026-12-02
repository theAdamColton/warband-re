// Request: a minimal network request class that resolves hostnames and sends
// strings over a socket.

#include <netdb.h>
#include <unistd.h>

#include "../rgl/rgl_string.h"
#include "../rgl/rgl_gl_common.h"

extern "C" int isalpha(int);

class Request
{
  public:
    static int GetHostAddress(const char *name);
    static void SendString(int fd, const rglString &str);
    static bool ValidHostChar(char c);
};

int Request::GetHostAddress(const char *name)
{
    hostent *h = gethostbyname(name);
    if (h == 0)
        return 0;
    return *(int *)h->h_addr_list[0];
}

void Request::SendString(int fd, const rglString &str)
{
    send(fd, str.char_p(), str.length, 0);
}
