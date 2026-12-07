// rglIni_file: a fixed-size table of 4096 key/value rglString pairs with a count.
#ifndef WBRE_RGL_INI_FILE_H
#define WBRE_RGL_INI_FILE_H

#include <cstddef>
#include <cstdio>
#include <cstdlib>

#include "rgl_string.h"

void rgl_warning(const char *fmt, ...);

class rglIni_file
{
  public:
    rglIni_file() : count(0) {}

    ~rglIni_file() {}

    // WBRE_EQUIV _ZN11rglIni_file4readEP8_IO_FILE: GCC 5.4 register allocation: ours keeps `this` in r13 and spills the line-start pointer, the target spills `this` to [rsp+8] and keeps the line base in r12 (identical control flow and locals)
    void read(_IO_FILE *file)
    {
        rglString key;
        rglString value;
        count = 0;
        while (!feof(file))
        {
            char line[256];
            int i = 0;
            char c;
            do
            {
                c = (char)fgetc(file);
                line[i] = c;
                i++;
            } while (!feof(file) && c != '\n' && i < 250);
            line[i] = '\0';
            if (line[0] != '#' && line[0] != '\n')
            {
                if (count > 0xfff)
                {
                    rgl_warning("Too many lines in Ini file. Ignoring...");
                }
                else
                {
                    parse_line(line, key, value);
                    key.convert_to_lowercase();
                    entries[count].key = key;
                    entries[count].value = value;
                    count++;
                }
            }
        }
    }

    void parse_line(const char *line, rglString &key, rglString &value)
    {
        int i = 0;
        key.clear();
        value.clear();

        const char *p = line;
        const char *start = p + 1;
        while (*p++ != 0)
        {
        }
        int len = (int)(p - start);
        int state = 0;
        for (; i < len; i++)
        {
            char c = line[i];
            if (c <= ' ' || c == '=')
            {
                if (state == 1)
                    state = 2;
                else if (state == 3)
                    state = 4;
            }
            else if (state == 0)
            {
                state = 1;
                key.append(c);
            }
            else if (state == 2)
            {
                state = 3;
                value.append(c);
            }
            else if (state == 1)
            {
                key.append(c);
            }
            else if (state == 3)
            {
                value.append(c);
            }
        }
    }

    // WBRE_EQUIV _ZN11rglIni_file8find_keyERK9rglString: GCC 5.4 register allocation: target keeps key in r14 and mirrors the index into r13 for the return, ours keeps key in r13 and returns ebx directly; identical loop logic
    int find_key(const rglString &key)
    {
        int i = 0;
        while (i < count)
        {
            if (entries[i].key.same_as(key))
                return i;
            i++;
        }
        return -1;
    }

    // WBRE_EQUIV _ZN11rglIni_file22get_int_value_with_keyERK9rglString: GCC 5.4 loop rotation and register allocation (ours places the increment on the loop-back edge, target at loop head); identical logic
    long get_int_value_with_key(const rglString &key)
    {
        int i = 0;
        while (i < count)
        {
            if (entries[i].key.same_as(key))
                return strtol(entries[i].value.char_p(), nullptr, 10);
            i++;
        }
        return 0;
    }

    // WBRE_EQUIV _ZN11rglIni_file24get_float_value_with_keyERK9rglString: GCC 5.4 loop rotation and register allocation (ours places the increment on the loop-back edge, target at loop head); identical logic. noinline keeps callers' real out-of-line call sites (the original binary has this as its own function).
    __attribute__((noinline)) float get_float_value_with_key(const rglString &key)
    {
        int i = 0;
        while (i < count)
        {
            if (entries[i].key.same_as(key))
                return (float)strtod(entries[i].value.char_p(), nullptr);
            i++;
        }
        return 0;
    }
    // WBRE_EQUIV _ZN11rglIni_file22get_hex_value_with_keyERK9rglString: GCC 5.4 prologue scheduling (interleaved mov/push) and register allocation (running pointer for same_as via rbp vs index-based); loop structure produces 199B vs target 177B
    // noinline: Starting_window::activate() calls it out of line (0xedb670).
    __attribute__((noinline)) unsigned int get_hex_value_with_key(const rglString &key)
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
