// rglIO_binary_stream: in-memory binary reader (rglIO_Stream subclass).

#ifndef WBRE_RGL_IO_H
#define WBRE_RGL_IO_H

class rglIO_binary_stream
{
  public:
    rglIO_binary_stream &operator>>(unsigned char &v);
    rglIO_binary_stream &operator>>(long long &v);
    rglIO_binary_stream &operator>>(unsigned long long &v);

  private:
    char pad_0[0xb0]; // rglIO_Stream base + unknown
    int pos;          // 0xb0
    char *buffer;     // 0xb8
};

#endif
