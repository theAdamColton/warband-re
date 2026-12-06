// IO streams. rglIO_Stream is the shared buffer/position base: m_b is an rglString
// used as the raw byte buffer (m_b.data = buffer, m_b.cursor = position) and m_a
// holds the file name (used by the text stream's end-of-file error). The classes
// are polymorphic; the virtual functions are declared in the original vtable
// order (flush is slot 27, at 0xd8). Bodies that are not reconstructed yet stay
// declared only.

#ifndef WBRE_RGL_IO_H
#define WBRE_RGL_IO_H

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../../include/rgl_math.h"
#include "rgl_snprintf.h"
#include "rgl_string.h"

void rgl_error(const char *fmt, ...);
_IO_FILE *fcaseopen(const char *name, const char *mode);
unsigned int rgl_file_size(struct _IO_FILE *file);

class rglStream_manip; // manipulator tag, ignored by the stream operators

class rglIO_Stream
{
  public:
    rglIO_Stream()
    {
        f_a0 = 0;
        m_auto_flush = false;
        m_flushed_length = 0;
        f_ac = false;
    }

    virtual void clear()
    {
        m_b.clear();
        m_b.reset_cursor();
    }

    virtual void reset_to_buffer_start()
    {
        m_b.reset_cursor();
    }

    virtual rglIO_Stream &operator<<(rglStream_manip const &) = 0;
    virtual rglIO_Stream &operator<<(rglString const &) = 0;
    virtual rglIO_Stream &operator<<(char const *) = 0;
    virtual rglIO_Stream &operator<<(unsigned char const &) = 0;
    virtual rglIO_Stream &operator<<(int const &) = 0;
    virtual rglIO_Stream &operator<<(unsigned int const &) = 0;
    virtual rglIO_Stream &operator<<(unsigned long const &) = 0;
    virtual rglIO_Stream &operator<<(long long const &) = 0;
    virtual rglIO_Stream &operator<<(unsigned long long const &) = 0;
    virtual rglIO_Stream &operator<<(bool const &) = 0;
    virtual rglIO_Stream &operator<<(float const &) = 0;
    virtual rglIO_Stream &operator<<(rglIO_Stream const &) = 0;
    virtual rglIO_Stream &operator>>(rglStream_manip const &) = 0;
    virtual rglIO_Stream &operator>>(rglString &) = 0;
    virtual rglIO_Stream &operator>>(unsigned char &) = 0;
    virtual rglIO_Stream &operator>>(int &) = 0;
    virtual rglIO_Stream &operator>>(long long &) = 0;
    virtual rglIO_Stream &operator>>(unsigned int &) = 0;
    virtual rglIO_Stream &operator>>(unsigned long long &) = 0;
    virtual rglIO_Stream &operator>>(bool &) = 0;
    virtual rglIO_Stream &operator>>(float &) = 0;
    virtual rglIO_Stream &operator>>(rglIO_Stream &) = 0;

    virtual bool eof()
    {
        return m_b.cursor >= m_b.length;
    }

    virtual void set_auto_flush(bool on)
    {
        m_auto_flush = on;
    }

    virtual bool get_auto_flush()
    {
        return m_auto_flush;
    }

    virtual bool flush()
    {
        return false;
    }

    virtual void seek_forward(int) {}
    virtual void seek_forward_string() {}
    virtual void seek_forward_string(int) {}

    rglString m_a;        // 0x08 file name
    int f_a0;             // 0xa0
    bool m_auto_flush;    // 0xa4
    int m_flushed_length; // 0xa8 bytes of m_b already written out
    bool f_ac;            // 0xac
    rglString m_b;        // 0xb0 byte buffer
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

    rglIO_binary_stream &operator>>(rglString &s)
    {
        int n;
        *this >> n;
        s = "";
        unsigned int count = n;
        s.get_front_str(m_b, count);
        return *this;
    }

    rglIO_binary_stream &operator>>(rglIO_Stream &other)
    {
        int n;
        *this >> n;
        other.clear();
        unsigned int count = n;
        other.m_b.get_front_str(m_b, count);
        return *this;
    }

    void seek_forward_string()
    {
        int n;
        *this >> n;
        m_b.cursor += n;
    }

    void seek_forward_string(int count)
    {
        int i = 0;
        while (i < count)
        {
            int n;
            *this >> n;
            m_b.cursor += n;
            i++;
        }
    }
};

// Base class for input binary file streams: provides file handle, open/fail/close.
class rglIO_Input_binary_file_stream : public rglIO_binary_stream
{
  public:
    // WBRE_EQUIV _ZN30rglIO_Input_binary_file_stream8try_openEPKc: same calls, order, and return values; the target zeroes eax explicitly on the failure path while GCC reuses the known-null rax from fcaseopen (register choice only)
    virtual unsigned char try_open(const char *filename)
    {
        m_a = filename;
        m_file = fcaseopen(filename, "rb");
        if (m_file == nullptr)
        {
            f_150 = true;
            return 0;
        }
        f_150 = false;
        unsigned int size = rgl_file_size(m_file);
        m_b.read_file(m_file, size);
        fclose(m_file);
        return !f_150;
    }

    virtual int open(const char *filename)
    {
        if (!try_open(filename))
        {
            rgl_error("Unable to open file: %s\n", filename);
            return -1;
        }
        return 0;
    }

    virtual bool fail()
    {
        return f_150;
    }

    virtual void close()
    {
        f_150 = true;
    }

    FILE *m_file; // 0x148
    bool f_150;   // 0x150
};

// Input binary file stream without caching. operator<< operations are no-ops
// (cannot write to an input stream).
class rglInput_binary_file_stream_no_cache : public rglIO_Input_binary_file_stream
{
  public:
    // WBRE_EQUIV _ZN36rglInput_binary_file_stream_no_cache8try_openEPKc: missing 2-byte xor eax,eax in failure path epilogue
    virtual unsigned char try_open(const char *filename)
    {
        m_a = filename;
        m_file = fcaseopen(filename, "rb");
        if (m_file == nullptr)
        {
            f_150 = true;
            return 0;
        }
        f_150 = false;
        return 1;
    }

    virtual int open(const char *filename)
    {
        if (!try_open(filename))
        {
            rgl_error("Unable to open file: %s\n", filename);
            return -1;
        }
        return 0;
    }

    rglInput_binary_file_stream_no_cache &operator<<(rglStream_manip const &)
    {
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator<<(rglString const &)
    {
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator<<(int const &)
    {
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator<<(unsigned int const &)
    {
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator<<(long long const &)
    {
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator<<(unsigned long long const &)
    {
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator<<(bool const &)
    {
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator<<(float const &)
    {
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator>>(rglStream_manip const &)
    {
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator>>(rglString &s)
    {
        int n;
        *this >> n;
        char *buf = (char *)operator new[](n + 1);
        fread(buf, 1, n, m_file);
        buf[n] = 0;
        s = buf;
        operator delete(buf);
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator>>(rglIO_Stream &)
    {
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator>>(unsigned char &v)
    {
        fread(&v, 1, 1, m_file);
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator>>(int &v)
    {
        fread(&v, sizeof v, 1, m_file);
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator>>(long long &v)
    {
        fread(&v, sizeof v, 1, m_file);
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator>>(unsigned int &v)
    {
        fread(&v, sizeof v, 1, m_file);
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator>>(unsigned long long &v)
    {
        fread(&v, sizeof v, 1, m_file);
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator>>(bool &v)
    {
        fread(&v, 1, 1, m_file);
        return *this;
    }

    rglInput_binary_file_stream_no_cache &operator>>(float &v)
    {
        fread(&v, sizeof v, 1, m_file);
        return *this;
    }

    bool eof()
    {
        if (m_file == nullptr)
            return true;
        return feof(m_file);
    }

    virtual void close()
    {
        if (m_file != nullptr)
            fclose(m_file);
        f_150 = true;
    }
};

class rglIO_text_stream : public rglIO_Stream
{
  public:
    ~rglIO_text_stream() {}

    void check_has_tokens()
    {
        if (!m_b.has_more_tokens())
            rgl_error("Unexpected End of File while reading file: %s", m_a.char_p());
    }

    rglIO_text_stream &operator<<(rglStream_manip const &)
    {
        return *this;
    }

    rglIO_text_stream &operator<<(rglString const &s)
    {
        m_b.append(s);
        m_b.append(rglString(" "));
        if (m_auto_flush)
            flush();
        return *this;
    }

    // Append s and a separating space; flush if auto-flush is on. Kept out of
    // line; the one hot caller (Statement_block::run_aux) uses write(), the
    // same body, which is inlined there.
    __attribute__((noinline)) rglIO_text_stream &operator<<(char const *s)
    {
        m_b.append(rglString(s));
        m_b.append(rglString(" "));
        if (m_auto_flush)
            flush();
        return *this;
    }

    void write(char const *s)
    {
        m_b.append(rglString(s));
        m_b.append(rglString(" "));
        if (m_auto_flush)
            flush();
    }

    rglIO_text_stream &operator<<(unsigned char const &v)
    {
        char buffer[0x80];
        sprintf(buffer, "%d", v);
        m_b.append(rglString(buffer));
        m_b.append(rglString(" "));
        if (m_auto_flush)
            flush();
        return *this;
    }
    rglIO_text_stream &operator<<(int const &v)
    {
        char buffer[0x80];
        sprintf(buffer, "%d", v);
        m_b.append(rglString(buffer));
        m_b.append(rglString(" "));
        if (m_auto_flush)
            flush();
        return *this;
    }
    rglIO_text_stream &operator<<(unsigned int const &v)
    {
        char buffer[0x80];
        sprintf(buffer, "%d", v);
        m_b.append(rglString(buffer));
        m_b.append(rglString(" "));
        if (m_auto_flush)
            flush();
        return *this;
    }
    rglIO_text_stream &operator<<(unsigned long const &v)
    {
        char buffer[0x80];
        sprintf(buffer, "%d", (int)v);
        m_b.append(rglString(buffer));
        m_b.append(rglString(" "));
        if (m_auto_flush)
            flush();
        return *this;
    }
    // WBRE_EQUIV _ZN17rglIO_text_streamlsERKx: same digit logic; GCC chooses this=r13/value=rbx instead of target this=rbx/value=rbp and lays the zero case out once rather than tail-duplicated
    rglIO_text_stream &operator<<(long long const &v)
    {
        int digits[32];
        rglString s;
        int n = 0;
        unsigned long long u = (unsigned long long)v;
        bool neg = false;
        if (v < 0)
        {
            u = -u;
            neg = true;
        }
        if (u == 0)
        {
            digits[0] = 0;
            n = 1;
        }
        else
        {
            while (u > 0)
            {
                digits[n++] = (int)(u % 10);
                u /= 10;
            }
        }
        if (neg)
            s.append('-');
        for (int i = 0; i < n; i++)
            s.append((char)(digits[n - 1 - i] + '0'));
        *this << s;
        if (m_auto_flush)
            flush();
        return *this;
    }
    // WBRE_EQUIV _ZN17rglIO_text_streamlsERKy: identical structure; GCC assigns this to rbp and the argument to rbx (target swaps the two callee-saved registers)
    rglIO_text_stream &operator<<(unsigned long long const &v)
    {
        int digits[32];
        rglString s;
        int n = 0;
        unsigned long long u = v;
        if (u == 0)
        {
            digits[0] = 0;
            n = 1;
        }
        while (u > 0)
        {
            digits[n++] = (int)(u % 10);
            u /= 10;
        }
        for (int i = 0; i < n; i++)
            s.append((char)(digits[n - 1 - i] + '0'));
        *this << s;
        if (m_auto_flush)
            flush();
        return *this;
    }
    rglIO_text_stream &operator<<(bool const &v)
    {
        if (v)
            m_b.append(rglString("1 "));
        else
            m_b.append(rglString("0 "));
        if (m_auto_flush)
            flush();
        return *this;
    }

    rglIO_text_stream &operator<<(float const &v)
    {
        char buffer[0x80];
        rgl_snprintf(buffer, 0x80, "%f ", v);
        m_b.append(rglString(buffer));
        if (m_auto_flush)
            flush();
        return *this;
    }

    rglIO_text_stream &operator<<(rglIO_Stream const &s)
    {
        int n = s.m_b.length;
        *this << n;
        m_b.append(rglString(" "));
        m_b.append(s.m_b);
        if (m_auto_flush)
            flush();
        return *this;
    }

    rglIO_text_stream &operator>>(rglStream_manip const &)
    {
        return *this;
    }

    rglIO_text_stream &operator>>(rglString &out)
    {
        rglString local;
        check_has_tokens();
        if (f_a0 == 1)
        {
            m_b.next_token_str(local);
            if (!local.same_as(out))
                rgl_error("format broken");
            f_a0 = 0;
        }
        else
        {
            m_b.next_token_str(out);
        }
        return *this;
    }

    rglIO_text_stream &operator>>(unsigned char &v)
    {
        check_has_tokens();
        char buffer[0x2000];
        int count;
        m_b.next_token(buffer, count);
        v = (unsigned char)strtol(buffer, nullptr, 10);
        return *this;
    }
    // WBRE_EQUIV _ZN17rglIO_text_streamrsERi: same token parse loop; GCC 5.4 folds the i<15 latch test to i<=14 and indexes the buffer through a pre-incremented pointer, while the target walks the pointer from buffer[0] and tests i==15
    rglIO_text_stream &operator>>(int &v)
    {
        check_has_tokens();
        char buffer[0x2000];
        int count;
        m_b.next_token(buffer, count);
        bool neg = false;
        int r = 0;
        int i = 0;
        char c = buffer[0];
        if (c > 0)
        {
            do
            {
                if (c == '-' && i == 0)
                    neg = true;
                else
                    r = r * 10 + (c - '0');
                i++;
                c = buffer[i];
            } while (i < 15 && c > 0);
        }
        v = neg ? -r : r;
        return *this;
    }
    rglIO_text_stream &operator>>(long long &v)
    {
        check_has_tokens();
        char buffer[0x2000];
        int count;
        m_b.next_token(buffer, count);
        bool neg = false;
        int start = 0;
        if (buffer[0] == '-')
        {
            neg = true;
            start = 1;
        }
        v = 0;
        long long mult = 1;
        long long result = 0;
        for (int i = count - 1; i >= start; i--)
        {
            result += (long long)(buffer[i] - '0') * mult;
            mult *= 10;
        }
        v = result;
        if (neg)
            v = -result;
        return *this;
    }
    // WBRE_EQUIV _ZN17rglIO_text_streamrsERj: same parse loop; GCC 5.4 reorders/moves the i==0 && c=='-' tests and goes branchless (setcc/or) while the target keeps two duplicated branch paths with a per-path i==15 check
    rglIO_text_stream &operator>>(unsigned int &v)
    {
        check_has_tokens();
        char buffer[0x2000];
        int count;
        m_b.next_token(buffer, count);
        bool neg = false;
        unsigned int r = 0;
        int i = 0;
        if (buffer[0] > 0)
        {
            do
            {
                if (i >= 15)
                    break;
                if (i == 0 && buffer[i] == '-')
                    neg = true;
                else
                    r = r * 10 + (unsigned)(buffer[i] - '0');
                i++;
            } while (buffer[i] > 0);
            if (neg)
                r = -r;
        }
        v = r;
        return *this;
    }
    rglIO_text_stream &operator>>(unsigned long long &v)
    {
        check_has_tokens();
        char buffer[0x2000];
        int count;
        m_b.next_token(buffer, count);
        v = 0;
        int i = count - 1;
        if (i >= 0)
        {
            long long multiplier = 1;
            long long result = 0;
            do
            {
                result += (long long)(buffer[i] - '0') * multiplier;
                multiplier *= 10;
                i--;
            } while (i != -1);
            v = (unsigned long long)result;
        }
        return *this;
    }
    rglIO_text_stream &operator>>(bool &v)
    {
        check_has_tokens();
        char buffer[0x2000];
        int count;
        m_b.next_token(buffer, count);
        v = (int)strtol(buffer, nullptr, 10) != 0;
        return *this;
    }

    rglIO_text_stream &operator>>(float &v)
    {
        check_has_tokens();
        char buffer[0x2000];
        int count;
        m_b.next_token(buffer, count);
        v = (float)strtod(buffer, nullptr);
        return *this;
    }
    rglIO_text_stream &operator>>(rglIO_Stream &s)
    {
        int count;
        *this >> count;
        s.clear();
        for (int i = 0; i < count; i++)
        {
            char c = m_b.data[m_b.cursor];
            m_b.cursor++;
            s.m_b.append(c);
        }
        return *this;
    }
};

// Input binary file stream with caching. operator<< operations are no-ops
// (cannot write to an input stream).
class rglInput_binary_file_stream : public rglIO_Input_binary_file_stream
{
  public:
    rglInput_binary_file_stream()
    {
        f_ac = true;
        f_150 = true;
        m_file = 0;
    }

    rglInput_binary_file_stream &operator<<(rglStream_manip const &)
    {
        return *this;
    }

    rglInput_binary_file_stream &operator<<(rglString const &)
    {
        return *this;
    }

    rglInput_binary_file_stream &operator<<(int const &)
    {
        return *this;
    }

    rglInput_binary_file_stream &operator<<(unsigned int const &)
    {
        return *this;
    }

    rglInput_binary_file_stream &operator<<(long long const &)
    {
        return *this;
    }

    rglInput_binary_file_stream &operator<<(unsigned long long const &)
    {
        return *this;
    }

    rglInput_binary_file_stream &operator<<(bool const &)
    {
        return *this;
    }

    rglInput_binary_file_stream &operator<<(float const &)
    {
        return *this;
    }
};

// Text stream written to a file: flush() writes the not yet written tail of
// the buffer. 0x158 bytes.
class rglIO_Output_text_file_stream : public rglIO_text_stream
{
  public:
    // WBRE_EQUIV _ZN29rglIO_Output_text_file_streamD1Ev: identical branches and side effects (open gate, discard -> clear+fclose, else flush tail with unconditional m_flushed_length store + fflush, fclose only when the write count matches, error/open flags set on every open path); codegen only: target pushes r15 + frame and merges the success/no-pending fclose into one shared call with a single flag block, GCC 5.4 keeps five pushes and duplicates the fclose/flag tails (329 vs 276 bytes)
    // WBRE_EQUIV _ZN29rglIO_Output_text_file_streamD2Ev: same function as D1 (alias in the target); same reasoning
    ~rglIO_Output_text_file_stream()
    {
        if (open)
        {
            if (discard)
            {
                m_b.clear();
                fclose(m_file);
            }
            else if (m_flushed_length < m_b.length)
            {
                int n = fwrite(m_b.char_p() + m_flushed_length, 1, m_b.length - m_flushed_length, m_file);
                bool ok = n == m_b.length - m_flushed_length;
                m_flushed_length = m_b.length;
                fflush(m_file);
                if (ok)
                    fclose(m_file);
            }
            else
                fclose(m_file);
            error = true;
            open = false;
        }
    }

    // WBRE_EQUIV _ZN29rglIO_Output_text_file_stream5flushEv: discard branch should be placed last, error zeroed before the open test
    bool flush()
    {
        bool error = false;
        if (discard)
            m_b.clear();
        else if (open && m_flushed_length < m_b.length)
        {
            int n = fwrite(m_b.char_p() + m_flushed_length, 1, m_b.length - m_flushed_length, m_file);
            error = n != m_b.length - m_flushed_length;
            m_flushed_length = m_b.length;
            fflush(m_file);
        }
        return error;
    }

    FILE *m_file; // 0x148
    bool error;   // 0x150
    bool open;    // 0x151
    bool discard; // 0x152
};

// Base class for output binary file streams.
class rglIO_Output_binary_file_stream : public rglIO_binary_stream
{
  public:
    rglIO_Output_binary_file_stream()
    {
        f_ac = true;
        f_150 = true;
        f_151 = false;
    }

    // WBRE_EQUIV _ZN31rglIO_Output_binary_file_stream4openEPKc: identical logic and success/failure return values; GCC omits the target's 4-byte label-alignment nop before the cold strerror block
    virtual int open(const char *filename)
    {
        m_a = filename;
        f_151 = false;
        m_file = fcaseopen(filename, "wb");
        if (m_file != nullptr)
        {
            f_150 = false;
            f_151 = true;
            return 0;
        }
        strerror(errno);
        f_150 = true;
        return -1;
    }

    // WBRE_EQUIV _ZN31rglIO_Output_binary_file_stream5flushEv: same calls/semantics; GCC 5.4 emits a duplicated shared-epilogue layout with the file pointer reloaded after fwrite and the error count recomputed from memory, vs the target's single prologue frame, file pointer kept in r12 across the calls, and count precomputed into ebp (scheduling/register allocation only)
    bool flush()
    {
        bool error = false;
        if (f_151 && m_flushed_length < m_b.length)
        {
            int n = fwrite(m_b.char_p() + m_flushed_length, 1, m_b.length - m_flushed_length, m_file);
            error = n != m_b.length - m_flushed_length;
            fflush(m_file);
            m_flushed_length = m_b.length;
        }
        return error;
    }

    FILE *m_file; // 0x148
    bool f_150;   // 0x150
    bool f_151;   // 0x151
};

// Binary file output stream. operator>> operations are no-ops
// (cannot read from an output stream).
class rglOutput_binary_file_stream : public rglIO_Output_binary_file_stream
{
  public:
    rglOutput_binary_file_stream &operator>>(rglStream_manip const &)
    {
        return *this;
    }

    rglOutput_binary_file_stream &operator>>(rglString &)
    {
        return *this;
    }

    rglOutput_binary_file_stream &operator>>(int &)
    {
        return *this;
    }

    rglOutput_binary_file_stream &operator>>(long long &)
    {
        return *this;
    }

    rglOutput_binary_file_stream &operator>>(unsigned int &)
    {
        return *this;
    }

    rglOutput_binary_file_stream &operator>>(unsigned long long &)
    {
        return *this;
    }

    rglOutput_binary_file_stream &operator>>(bool &)
    {
        return *this;
    }

    rglOutput_binary_file_stream &operator>>(float &)
    {
        return *this;
    }
};

// Binary file output stream with auto-flush. Writes directly to a FILE*, no
// buffer. operator>> operations are no-ops (cannot read from an output stream).
class rglOutput_binary_file_stream_auto_flush : public rglIO_binary_stream
{
  public:
    rglOutput_binary_file_stream_auto_flush &operator<<(rglStream_manip const &)
    {
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator<<(char const *s)
    {
        if (open)
        {
            int n = strlen(s);
            int i = 0;
            while (i < n)
            {
                m_bytes_written += (unsigned char)s[i];
                i++;
            }
            m_bytes_written += (unsigned char)n;
            m_bytes_written += (unsigned char)(n >> 24);
            m_bytes_written += (unsigned char)(n >> 8);
            m_bytes_written += (unsigned char)((n << 8) >> 24);
            fwrite(&n, 4, 1, m_file);
            fwrite(s, 1, n, m_file);
        }
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator<<(rglString const &s)
    {
        if (open)
        {
            int n = s.length;
            int i = 0;
            while (i < n)
            {
                m_bytes_written += (unsigned char)s[i];
                i++;
            }
            m_bytes_written += (unsigned char)n;
            m_bytes_written += (unsigned char)(n >> 24);
            m_bytes_written += (unsigned char)(n >> 8);
            m_bytes_written += (unsigned char)((n << 8) >> 24);
            fwrite(&n, 4, 1, m_file);
            fwrite(s.char_p(), 1, n, m_file);
        }
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator<<(unsigned char const &v)
    {
        if (open)
        {
            m_bytes_written += v;
            fwrite(&v, 1, 1, m_file);
        }
        return *this;
    }

    // WBRE_EQUIV _ZN39rglOutput_binary_file_stream_auto_flushlsERKi: identical sum of the 4 bytes and fwrite; GCC 5.4 re-associates the signed-int add chain (folds b0 into m before b3 instead of b3 first) so the intermediate adds differ, final value and side effects identical
    rglOutput_binary_file_stream_auto_flush &operator<<(int const &v)
    {
        if (open)
        {
            unsigned char b1 = (unsigned char)(v >> 8);
            m_bytes_written += (unsigned char)(v >> 24);
            m_bytes_written += (unsigned char)v;
            m_bytes_written += b1;
            m_bytes_written += (unsigned char)((v << 8) >> 24);
            fwrite(&v, 4, 1, m_file);
        }
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator<<(unsigned int const &v)
    {
        if (open)
        {
            unsigned char b1 = (unsigned char)(v >> 8);
            m_bytes_written += (unsigned char)(v >> 24);
            m_bytes_written += (unsigned char)v;
            m_bytes_written += b1;
            m_bytes_written += (unsigned char)((v << 8) >> 24);
            fwrite(&v, 4, 1, m_file);
        }
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator<<(long long const &v)
    {
        if (open)
        {
            m_bytes_written += (unsigned char)v;
            m_bytes_written += (unsigned char)(v >> 8);
            m_bytes_written += (unsigned char)(v >> 16);
            m_bytes_written += (unsigned char)(v >> 24);
            m_bytes_written += (unsigned char)(v >> 32);
            m_bytes_written += (unsigned char)(v >> 40);
            m_bytes_written += (unsigned char)(v >> 48);
            m_bytes_written += (unsigned char)(v >> 56);
            fwrite(&v, 8, 1, m_file);
        }
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator<<(unsigned long long const &v)
    {
        if (open)
        {
            m_bytes_written += (unsigned char)v;
            m_bytes_written += (unsigned char)(v >> 8);
            m_bytes_written += (unsigned char)(v >> 16);
            m_bytes_written += (unsigned char)(v >> 24);
            m_bytes_written += (unsigned char)(v >> 32);
            m_bytes_written += (unsigned char)(v >> 40);
            m_bytes_written += (unsigned char)(v >> 48);
            m_bytes_written += (unsigned char)(v >> 56);
            fwrite(&v, 8, 1, m_file);
        }
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator<<(bool const &v)
    {
        if (open)
        {
            m_bytes_written += (unsigned char)v;
            fwrite(&v, 1, 1, m_file);
        }
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator<<(float const &v)
    {
        if (open)
        {
            unsigned int u = *reinterpret_cast<unsigned int const *>(&v);
            unsigned char b1 = (unsigned char)(u >> 8);
            m_bytes_written += (unsigned char)(u >> 24);
            m_bytes_written += (unsigned char)u;
            m_bytes_written += b1;
            m_bytes_written += (unsigned char)((u << 8) >> 24);
            fwrite(&v, 4, 1, m_file);
        }
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator<<(rglIO_Stream const &)
    {
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator>>(rglStream_manip const &)
    {
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator>>(rglString &)
    {
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator>>(int &)
    {
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator>>(long long &)
    {
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator>>(unsigned int &)
    {
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator>>(unsigned long long &)
    {
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator>>(bool &)
    {
        return *this;
    }

    rglOutput_binary_file_stream_auto_flush &operator>>(float &)
    {
        return *this;
    }

    bool flush()
    {
        return false;
    }

    FILE *m_file;                       // 0x148
    bool f_150;                         // 0x150
    bool open;                          // 0x151
    unsigned long long m_bytes_written; // 0x158
};

// Input text file stream: loads the whole file into the text buffer.
class rglIO_Input_text_file_stream : public rglIO_text_stream
{
  public:
    rglIO_Input_text_file_stream() : m_file(0), f_150(true) {}

    // WBRE_EQUIV _ZN28rglIO_Input_text_file_stream8try_openEPKc: identical calls and logic; only the failure-path epilogue differs (GCC drops the redundant xor eax,eax)
    unsigned char try_open(const char *filename)
    {
        m_a = filename;
        m_file = fcaseopen(filename, "r");
        if (m_file == nullptr)
        {
            f_150 = true;
            return 0;
        }
        f_150 = false;
        unsigned int size = rgl_file_size(m_file);
        m_b.read_file(m_file, size);
        fclose(m_file);
        return !f_150;
    }

    // Kept out of line: the callers (e.g. Game::load_map_data) call it.
    __attribute__((noinline)) int open(const char *filename)
    {
        m_a = filename;
        m_file = fcaseopen(filename, "r");
        if (m_file == nullptr)
            f_150 = true;
        else
        {
            f_150 = false;
            unsigned int size = rgl_file_size(m_file);
            m_b.read_file(m_file, size);
            fclose(m_file);
        }
        if (f_150)
        {
            rgl_error("Unable to open %s", filename);
            return -1;
        }
        return 0;
    }

    FILE *m_file; // 0x148
    bool f_150;   // 0x150
};

// Input text file stream. operator<< operations are no-ops
// (cannot write to an input stream).
class rglInput_text_file_stream : public rglIO_Input_text_file_stream
{
  public:
    rglInput_text_file_stream &operator<<(rglStream_manip const &)
    {
        return *this;
    }

    rglInput_text_file_stream &operator<<(rglString const &)
    {
        return *this;
    }

    rglInput_text_file_stream &operator<<(int const &)
    {
        return *this;
    }

    rglInput_text_file_stream &operator<<(unsigned int const &)
    {
        return *this;
    }

    rglInput_text_file_stream &operator<<(long long const &)
    {
        return *this;
    }

    rglInput_text_file_stream &operator<<(unsigned long long const &)
    {
        return *this;
    }

    rglInput_text_file_stream &operator<<(bool const &)
    {
        return *this;
    }

    rglInput_text_file_stream &operator<<(float const &)
    {
        return *this;
    }
};

// Text file output stream. operator>> operations are no-ops
// (cannot read from an output stream).
class rglOutput_text_file_stream : public rglIO_Output_text_file_stream
{
  public:
    // WBRE_EQUIV _ZN26rglOutput_text_file_streamD1Ev: the target's D1 is byte-identical to the base
    // rglIO_Output_text_file_stream D1 (the derived class adds nothing); our codegen of that body is
    // the same one already recorded for the base (5 pushes + duplicated fclose/flag tails vs the
    // target's merged single call). Branches, calls and field effects are identical.
    // WBRE_EQUIV _ZN26rglOutput_text_file_streamD2Ev: same function as D1 (alias in the target).
    ~rglOutput_text_file_stream() {}

    rglOutput_text_file_stream &operator>>(rglStream_manip const &)
    {
        return *this;
    }

    rglOutput_text_file_stream &operator>>(rglString &)
    {
        return *this;
    }

    rglOutput_text_file_stream &operator>>(int &)
    {
        return *this;
    }

    rglOutput_text_file_stream &operator>>(long long &)
    {
        return *this;
    }

    rglOutput_text_file_stream &operator>>(unsigned int &)
    {
        return *this;
    }

    rglOutput_text_file_stream &operator>>(unsigned long long &)
    {
        return *this;
    }

    rglOutput_text_file_stream &operator>>(bool &)
    {
        return *this;
    }

    rglOutput_text_file_stream &operator>>(float &)
    {
        return *this;
    }
};

// The engine log (rgl_log.txt).
extern rglIO_Output_text_file_stream rgl_log;

inline rglIO_Stream &operator<<(rglIO_Stream &s, const rglVec3 &v)
{
    s << v.x << v.y << v.z;
    return s;
}

__attribute__((noinline)) inline rglIO_Stream &operator>>(rglIO_Stream &s, rglVec3 &v)
{
    s >> v.x >> v.y >> v.z;
    return s;
}

#endif
