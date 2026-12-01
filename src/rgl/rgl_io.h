// IO streams. rglIO_Stream is the shared buffer/position base: m_b is an rglString
// used as the raw byte buffer (m_b.data = buffer, m_b.cursor = position) and m_a
// holds the file name (used by the text stream's end-of-file error). The original
// classes are polymorphic; we only reconstruct the non-virtual member functions, so
// the vtable slot at offset 0 is left as a pad and the virtual bodies (seek_forward_
// string, the text-stream tokenisers, the base constructor) stay undefined.

#ifndef WBRE_RGL_IO_H
#define WBRE_RGL_IO_H

#include <cstring>

#include "rgl_string.h"

class rglStream_manip; // manipulator tag, ignored by the stream operators

class rglIO_Stream
{
  public:
    bool eof()
    {
        return m_b.cursor >= m_b.length;
    }

    void set_auto_flush(bool on)
    {
        m_auto_flush = on;
    }

    bool get_auto_flush()
    {
        return m_auto_flush;
    }

    bool flush()
    {
        return false;
    }

    void seek_forward(int) {}
    void seek_forward_string() {}
    void seek_forward_string(int) {}

    void reset_to_buffer_start()
    {
        m_b.reset_cursor();
    }

    void clear()
    {
        m_b.clear();
        m_b.reset_cursor();
    }

  private:
    char pad0_[0x08]; // 0x00 vtable slot (the original class is polymorphic)

  public:
    rglString m_a; // 0x08 file name

  private:
    char pad1_[0x6c]; // 0x38

  public:
    bool m_auto_flush; // 0xa4

  private:
    char pad2_[0xb]; // 0xa5

  public:
    rglString m_b; // 0xb0 byte buffer
};

class rglIO_binary_stream : public rglIO_Stream
{
  public:
    rglIO_binary_stream &operator<<(rglStream_manip const &)
    {
        return *this;
    }

    rglIO_binary_stream &operator>>(rglStream_manip const &)
    {
        return *this;
    }

    void seek_forward(int n)
    {
        m_b.cursor += n;
    }

    rglIO_binary_stream &operator<<(unsigned int const &v)
    {
        m_b.push_back(&v, sizeof v);
        return *this;
    }

    rglIO_binary_stream &operator<<(float const &v)
    {
        m_b.push_back(&v, sizeof v);
        return *this;
    }

    rglIO_binary_stream &operator<<(int const &v)
    {
        m_b.push_back(&v, sizeof v);
        return *this;
    }

    rglIO_binary_stream &operator<<(bool const &v)
    {
        m_b.push_back(&v, sizeof v);
        return *this;
    }

    rglIO_binary_stream &operator<<(unsigned long const &v)
    {
        m_b.push_back(&v, 4);
        return *this;
    }

    rglIO_binary_stream &operator<<(unsigned long long const &v)
    {
        m_b.push_back(&v, sizeof v);
        return *this;
    }

    rglIO_binary_stream &operator<<(long long const &v)
    {
        m_b.push_back(&v, sizeof v);
        return *this;
    }

    rglIO_binary_stream &operator<<(unsigned char const &v)
    {
        m_b.push_back(&v, sizeof v);
        return *this;
    }

    rglIO_binary_stream &operator<<(char const *s)
    {
        int n = strlen(s);
        m_b.push_back(&n, sizeof n);
        m_b.push_back(s, n);
        return *this;
    }

    rglIO_binary_stream &operator<<(rglString const &s)
    {
        int n = s.length;
        m_b.push_back(&n, sizeof n);
        m_b.push_back(s.char_p(), n);
        return *this;
    }

    rglIO_binary_stream &operator<<(rglIO_Stream const &s)
    {
        int n = s.m_b.length - s.m_b.cursor;
        m_b.push_back(&n, sizeof n);
        if (n > 0)
            m_b.push_back(s.m_b.buffer_p(), n);
        return *this;
    }

    rglIO_binary_stream &operator>>(unsigned int &v)
    {
        v = *reinterpret_cast<unsigned int *>(m_b.data + m_b.cursor);
        m_b.cursor += sizeof v;
        return *this;
    }

    rglIO_binary_stream &operator>>(int &v)
    {
        v = *reinterpret_cast<int *>(m_b.data + m_b.cursor);
        m_b.cursor += sizeof v;
        return *this;
    }

    rglIO_binary_stream &operator>>(float &v)
    {
        memcpy(&v, m_b.data + m_b.cursor, sizeof v);
        m_b.cursor += sizeof v;
        return *this;
    }

    rglIO_binary_stream &operator>>(bool &v)
    {
        *reinterpret_cast<unsigned char *>(&v) = *reinterpret_cast<unsigned char *>(m_b.data + m_b.cursor);
        m_b.cursor += sizeof v;
        return *this;
    }

    rglIO_binary_stream &operator>>(unsigned char &v)
    {
        v = *reinterpret_cast<unsigned char *>(m_b.data + m_b.cursor);
        m_b.cursor += sizeof v;
        return *this;
    }

    rglIO_binary_stream &operator>>(long long &v)
    {
        memcpy(&v, m_b.data + m_b.cursor, sizeof v);
        m_b.cursor += sizeof v;
        return *this;
    }

    rglIO_binary_stream &operator>>(unsigned long long &v)
    {
        memcpy(&v, m_b.data + m_b.cursor, sizeof v);
        m_b.cursor += sizeof v;
        return *this;
    }
};

class rglIO_text_stream : public rglIO_Stream
{
  public:
    rglIO_text_stream &operator<<(rglStream_manip const &)
    {
        return *this;
    }

    rglIO_text_stream &operator>>(rglStream_manip const &)
    {
        return *this;
    }
};

#endif
