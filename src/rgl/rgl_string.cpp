// rglString: the engine's own string class.
//
// Only the members that byte-match the target's 5.4.0 objects are defined
// here. The remaining members of the class live in 4.7.3 objects in the
// target (their CMOV/branch/register idiom and 32-bit size_t do not
// reproduce under the 5.4.0 match toolchain), so they stay declared in
// rgl_string.h but undefined.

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
    capacity = 128;
    length = 0;
    inline_storage[0] = 0;
    cursor = 0;
    data = inline_storage;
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
