// rgl threading helpers (reconstructed).
#include <pthread.h>

// 32-bit in the original: callers compare eax against int globals
// (main_thread_id), and the narrowing is why pthread_self() isn't tail-called.
unsigned int rgl_get_thread_id()
{
    return pthread_self();
}
