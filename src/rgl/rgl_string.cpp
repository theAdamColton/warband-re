// rglString: the engine's own string class.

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
