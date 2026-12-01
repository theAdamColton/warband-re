// rglIO_binary_stream: in-memory binary reader (rglIO_Stream subclass).
//
// The readers are inline in the class (weak symbols in the original), so the
// two byte-identical 8-byte overloads stay separate functions.

#ifndef WBRE_RGL_IO_H
#define WBRE_RGL_IO_H

#include <cstring>

class rglIO_binary_stream
{
  public:
    rglIO_binary_stream &operator>>(unsigned char &v)
    {
        v = *reinterpret_cast<unsigned char *>(buffer + pos);
        pos += sizeof v;
        return *this;
    }

    rglIO_binary_stream &operator>>(long long &v)
    {
        memcpy(&v, buffer + pos, sizeof v);
        pos += sizeof v;
        return *this;
    }

    rglIO_binary_stream &operator>>(unsigned long long &v)
    {
        memcpy(&v, buffer + pos, sizeof v);
        pos += sizeof v;
        return *this;
    }

  private:
    char pad_0[0xb0]; // rglIO_Stream base + unknown
    int pos;          // 0xb0
    char *buffer;     // 0xb8
};

#endif
