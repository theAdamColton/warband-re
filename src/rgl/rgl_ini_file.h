// rglIni_file: a fixed-size table of 4096 key/value rglString pairs with a count.
#ifndef WBRE_RGL_INI_FILE_H
#define WBRE_RGL_INI_FILE_H

#include <cstddef>
#include <cstdio>
#include <cstdlib>

#include "rgl_string.h"

class rglIni_file
{
  public:
    rglIni_file() : count(0) {}

    ~rglIni_file() {}

    int find_key(const rglString &key);
    long get_int_value_with_key(const rglString &key);
    float get_float_value_with_key(const rglString &key);
    // WBRE_EQUIV _ZN11rglIni_file22get_hex_value_with_keyERK9rglString: GCC 5.4 prologue scheduling (interleaved mov/push) and register allocation (running pointer for same_as via rbp vs index-based); loop structure produces 199B vs target 177B
    unsigned int get_hex_value_with_key(const rglString &key)
    {
        unsigned int result = 0;
        int i = 0;
        for (;;)
        {
            if (i >= count)
                break;
            if (entries[i].key.same_as(key))
            {
                sscanf(entries[i].value.char_p(), "%x", &result);
                break;
            }
            i++;
        }
        return result;
    }

    struct
    {
        rglString key;
        rglString value;
    } entries[0x1000]; // +0x000000
    int count;         // +0x130000
};

#endif
