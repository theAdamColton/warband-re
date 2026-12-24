// Deliberately broken replacement: the crash handler must attribute it.
#include <cstdlib>

int answer(int x)
{
    if (x > 0)
        std::abort();
    return x;
}
