// rgl threading helpers (reconstructed).
#include <pthread.h>

unsigned long rgl_get_thread_id()
{
    return pthread_self();
}
