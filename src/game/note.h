// Note: a large data structure written/read through rglIO_Stream.
// Layout: 16 ints, 16 rglStrings, 1 int, 1 bool.

#ifndef WBRE_NOTE_H
#define WBRE_NOTE_H

#include "../rgl/rgl_io.h"

struct Note
{
    int f_int[16];           // 0x00
    rglString f_strings[16]; // 0x40
    int f_last_int;          // 0x9C0
    bool f_last_bool;        // 0x9C4
};

inline rglIO_Stream &operator<<(rglIO_Stream &s, const Note &n)
{
    for (int i = 0; i < 16; ++i)
    {
        s << n.f_strings[i];
        s << n.f_int[i];
        s << n.f_last_int;
        s << n.f_last_bool;
    }
    return s;
}

#endif
