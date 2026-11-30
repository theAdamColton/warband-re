// rglIO_binary_stream: in-memory binary reader.
#include <cstring>

class rglIO_binary_stream
{
  public:
    rglIO_binary_stream &operator>>(unsigned char &v);
    rglIO_binary_stream &operator>>(unsigned long long &v);

  private:
    char pad_0[0xb0]; // rglIO_Stream base + unknown
    int pos;          // 0xb0
    char *buffer;     // 0xb8
};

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
