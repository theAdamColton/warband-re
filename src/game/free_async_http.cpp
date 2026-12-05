// Free function: async http request thread entry.

#include <ctime>

#include "../../include/basic_game.h"
#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_string.h"

class Network_manager
{
  public:
    rglString send_http_request(rglString const &url);

    char pad_0[0x98];
    rglCritical_section http_cs; // 0x98
};

extern Network_manager network_manager;

// Waits until the response queue (basic_game.m_2f8, 8 slots) has room, stores the
// response, then frees the request string packed in `param`.
// WBRE_EQUIV _Z23send_async_http_messagePv: identical statements and call sequence (enter/leave
// around the count>7 wait, nanosleep(10ms), response store, count++, request/param frees); the
// target keeps the wait path as an out-of-line cold block after the epilogue (leave, nanosleep,
// jmp back to enter) while GCC 5.4 rotates the loop and lays the wait blocks mid-function, and
// the exception cleanup paths are ordered differently.
int send_async_http_message(void *param)
{
    rglString *request = *(rglString **)param;
    rglString response = network_manager.send_http_request(*request);
    for (;;)
    {
        network_manager.http_cs.enter(true);
        if (basic_game.http_request_count < 8)
            break;
        network_manager.http_cs.leave(true);
        struct timespec ts;
        ts.tv_sec = 0;
        ts.tv_nsec = 10000000;
        nanosleep(&ts, 0);
    }
    basic_game.m_2f8[basic_game.http_request_count] = response;
    basic_game.http_request_count++;
    network_manager.http_cs.leave(true);
    if (request != 0)
    {
        request->~rglString();
        operator delete(request);
    }
    operator delete(param);
    return 0;
}