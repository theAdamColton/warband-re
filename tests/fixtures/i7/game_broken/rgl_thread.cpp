// I7 (c): deliberately broken replacement; the crash handler must name it.
#include <cstdlib>

unsigned long rgl_get_thread_id()
{
    abort();
}
