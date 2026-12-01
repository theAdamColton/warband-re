// rglIO_binary_stream: in-memory binary reader.
#include <cstring>

#include "rgl_io.h"

rglIO_binary_stream &rglIO_binary_stream::operator>>(unsigned char &v)
{
    v = *reinterpret_cast<unsigned char *>(buffer + pos);
    pos += sizeof v;
    return *this;
}

rglIO_binary_stream &rglIO_binary_stream::operator>>(unsigned long long &v)
{
    memcpy(&v, buffer + pos, sizeof v);
    pos += sizeof v;
    return *this;
}
