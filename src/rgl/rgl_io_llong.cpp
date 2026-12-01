// rglIO_binary_stream: 8-byte signed reader.
//
// Kept in its own translation unit from the unsigned 8-byte overload
// (rgl_io.cpp) because the two have byte-identical bodies; compiled together
// they would be folded into one by ICF, but the original ships both as
// separate functions.
#include <cstring>

#include "rgl_io.h"

rglIO_binary_stream &rglIO_binary_stream::operator>>(long long &v)
{
    memcpy(&v, buffer + pos, sizeof v);
    pos += sizeof v;
    return *this;
}
