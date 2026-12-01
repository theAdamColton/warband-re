// rglString: the engine's own string class.

#include <cstdlib>
#include <cstring>

#include "rgl_string.h"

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

int rglString::operator!=(const char *other) const
{
    return (*this == other) ^ 1;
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
