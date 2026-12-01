// rglKeys: keyboard state. The pure int/short conversions are static helpers
// that do not touch the instance.

#include "rgl_keys.h"

// Two key states packed into one: high word a, low word b.
int rglKeys::shorts_to_int(short &a, short &b)
{
    return a << 16 | b;
}

void rglKeys::int_to_shorts(int &a, short &b, short &c)
{
    c = (short)a;
    a >>= 16;
    b = a;
}
