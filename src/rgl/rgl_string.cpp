// rglString: the engine's own string class.

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "rgl_string.h"

namespace
{
// The target inlines its assert-check thunks; reproduce a frameless single call.
void rgl_string_bounds_fail()
{
    abort();
}
} // namespace

void rglString::replace_underscores_with_spaces()
{
    for (int i = 0; i < length; i++)
        if (data[i] == '_')
            data[i] = ' ';
}

void rglString::replace_spaces_with_underscores()
{
    for (int i = 0; i < length; i++)
        if (data[i] == ' ')
            data[i] = '_';
}

void rglString::convert_to_uppercase()
{
    for (int i = 0; i < length; i++)
        if (data[i] >= 'a' && data[i] <= 'z')
            data[i] -= 'a' - 'A';
}

void rglString::convert_to_lowercase()
{
    for (int i = 0; i < length; i++)
        if (data[i] >= 'A' && data[i] <= 'Z')
            data[i] += 'a' - 'A';
}

// Index of the last c, or length if absent.
int rglString::rgl_find_last_of(char c) const
{
    int r = length;
    for (int i = 0; i < length; i++)
        if (data[i] == c)
            r = i;
    return r;
}

void rglString::reset_cursor()
{
    cursor = 0;
}

char *rglString::buffer_p() const
{
    return data ? data + cursor : (char *)&data;
}

void rglString::clear()
{
    length = 0;
    if (data != 0)
        data[0] = 0;
}

rglString::~rglString()
{
    if (data != (char *)this + 24)
        free(data);
}

bool rglString::operator==(const rglString &other) const
{
    return strcmp(data, other.data) == 0;
}

void rglString::capitalize_initial()
{
    if (length <= 0)
        return;
    unsigned char c = data[0];
    if (c >= 'a' && c <= 'z')
        data[0] = c - ('a' - 'A');
}

void rglString::str_init()
{
    capacity = 128;
    length = 0;
    inline_storage[0] = 0;
    cursor = 0;
    data = inline_storage;
}

rglString::rglString()
{
    data = inline_storage;
    capacity = 128;
    length = 0;
    inline_storage[0] = 0;
    cursor = 0;
}

char *rglString::operator[](unsigned int i) const
{
    if (length <= i)
        rgl_string_bounds_fail();
    return data + i;
}

char *rglString::char_p() const
{
    char *d = data;
    return d ? d : (char *)&data;
}

bool rglString::operator!=(const char *other) const
{
    return (*this == other) ^ 1;
}

bool rglString::operator>(const rglString &other) const
{
    if (length == 0)
        return false;
    if (other.length == 0)
        return true;
    return strcmp(data, other.data) > 0;
}

void rglString::push_back(const void *src, unsigned int count)
{
    int len = length;
    int newlen = len + count;
    if (newlen != 0)
    {
        ensure_length_impl(newlen);
        len = length;
    }
    memcpy(data + len, src, count);
    length = newlen;
    data[newlen] = 0;
}

bool rglString::operator<=(const rglString &other) const
{
    if (length == 0)
        return true;
    if (other.length == 0)
        return false;
    return strcmp(data, other.data) <= 0;
}

bool rglString::operator<(const rglString &other) const
{
    if (other.length == 0)
        return false;
    if (length == 0)
        return true;
    return strcmp(other.data, data) > 0;
}

bool rglString::operator>=(const rglString &other) const
{
    if (other.length == 0)
        return true;
    if (length == 0)
        return false;
    return strcmp(other.data, data) <= 0;
}

bool rglString::same_as(const rglString &other) const
{
    if (length == other.length && length != 0 && other.length != 0)
        return strcmp(data, other.data) == 0;
    return (length | other.length) == 0;
}

void rglString::append(char c)
{
    int newlen = length + 1;
    if (newlen != 0)
        ensure_length_impl(newlen);
    data[length] = c;
    data[length + 1] = 0;
    length++;
}

void rglString::read_file(struct _IO_FILE *file, unsigned int count)
{
    unsigned int n = count + 1;
    if (n != 0)
        ensure_length_discard_impl(n);
    unsigned int r = fread(data, 1, count, file);
    data[r] = 0;
    length = r;
}

rglString::rglString(const char *other)
{
    capacity = 128;
    data = inline_storage;
    length = 0;
    inline_storage[0] = 0;
    cursor = 0;
    unsigned int len = strlen(other);
    if (len != 0)
    {
        ensure_length_discard_impl(len);
        memcpy(data, other, len + 1);
        length = len;
    }
}

rglString::rglString(const rglString &other)
{
    str_init();
    unsigned int len = other.get_length();
    if (len != 0)
    {
        ensure_length_discard_impl(len);
        memcpy(data, other.data, len + 1);
        length = len;
    }
}

rglString &rglString::operator=(const rglString &other)
{
    int len = other.length;
    if (len != 0)
    {
        ensure_length_discard_impl(len);
        memcpy(data, other.data, (unsigned int)len);
    }
    length = len;
    if (data != 0)
        data[len] = 0;
    cursor = other.cursor;
}

bool rglString::operator==(const char *other) const
{
    if (length == 0 && *other == 0)
        return true;
    if (length == 0 || *other == 0)
        return false;
    return strcmp(data, other) == 0;
}

void rglString::append(const rglString &other)
{
    if (other.data == 0)
        return;
    int newlen = length + other.get_length();
    if (newlen != 0)
        ensure_length_impl(newlen);
    memcpy(data + length, other.data, other.get_length() + 1);
    length = newlen;
}

rglString rglString::operator+(const rglString &other) const noexcept
{
    rglString r;
    r = *this;
    r.append(other);
    return r;
}

rglString &rglString::operator=(const char *other)
{
    int len = (int)strlen(other);
    if (len != 0)
    {
        ensure_length_discard_impl(len);
        memcpy(data, other, (unsigned int)len);
    }
    length = len;
    if (data != 0)
        data[len] = 0;
    cursor = 0;
}

// Characters kept verbatim by get_url_encoded: a 256-entry table that the
// original indexes with a (signed) char through its midpoint.
namespace
{
template <int... I> struct Index_seq
{
};
template <int N, int... I> struct Make_index_seq : Make_index_seq<N - 1, N - 1, I...>
{
};
template <int... I> struct Make_index_seq<0, I...>
{
    typedef Index_seq<I...> type;
};

constexpr char url_table_entry(int j)
{
    return j < 128 ? (j < 50 || (j >= 64 && j < 102))
                   : ((j >= 128 + '0' && j <= 128 + '9') || (j >= 128 + 'A' && j <= 128 + 'Z') ||
                      (j >= 128 + 'a' && j <= 128 + 'z'));
}

struct Url_table
{
    char v[256];
    template <int... I> constexpr Url_table(Index_seq<I...>) : v{url_table_entry(I)...} {}
};

const Url_table url_table((Make_index_seq<256>::type()));
} // namespace

rglString rglString::get_url_encoded(const bool &keep_query) const noexcept
{
    if (length > 0)
    {
        const char hex[17] = "0123456789ABCDEF";
        const char *p = data;
        char *out = new char[length * 3];
        const char *end = p + length;
        char *o = out;
        if (keep_query)
        {
            for (; p < end; p++)
            {
                *o++ = *p;
                if (*p == '?')
                {
                    p++;
                    break;
                }
            }
        }
        for (; p < end; p++)
        {
            if ((url_table.v + 128)[*p])
                *o++ = *p;
            else
            {
                *o++ = '%';
                *o++ = hex[*p >> 4];
                *o++ = hex[*p & 15];
            }
        }
        *o = 0;
        rglString tmp(out);
        delete[] out;
        return rglString(tmp);
    }
    return rglString(*this);
}
