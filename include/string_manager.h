// String_manager: the two string tables that mission and item string
// references index into.

#ifndef WBRE_STRING_MANAGER_H
#define WBRE_STRING_MANAGER_H

#include "basic_game.h"
#include "language_manager.h"

#include "../src/rgl/rgl_string.h"

class String_manager
{
  public:
    // One table row: the text itself and the translation id, 0x130 bytes.
    struct entry
    {
        rglString text; // 0x00
        rglString id;   // 0x98
    };

    enum
    {
        QUICK = 0x16
    };

    // WBRE_EQUIV _ZN14String_managerD1Ev: identical two delete[] loops; only GCC's register allocation of this/cursor differs (target keeps this in rbp and the array in r12, we swap them)
    // WBRE_EQUIV _ZN14String_managerD2Ev: same body as D1 (alias in the target)
    ~String_manager()
    {
        delete[] strings;
        delete[] quick_strings;
    }

    // type 0 indexes the string registers of basic_game, type QUICK the quick
    // table and anything else the main table; the id of a row is translated,
    // falling back to the row's own text.
    rglString get_string(int index, int type);

    entry *strings;          // 0x00
    entry *quick_strings;    // 0x08
    int strings_count;       // 0x10
    int quick_strings_count; // 0x14
};

extern String_manager string_manager;

inline rglString String_manager::get_string(int index, int type)
{
    if (type == 0)
    {
        if ((unsigned int)index < 128)
            return basic_game.m_2cc0[index];
        return "Invalid String-register!";
    }
    if (type == QUICK)
    {
        if (index >= 0 && index < quick_strings_count)
        {
            entry &e = quick_strings[index];
            const rglString *text = language_manager.get_data_text(e.id);
            return text != 0 ? *text : e.text;
        }
        return "Invalid Quick-String!";
    }
    else
    {
        if (index >= 0 && index < strings_count)
        {
            entry &e = strings[index];
            const rglString *text = language_manager.get_data_text(e.id);
            return text != 0 ? *text : e.text;
        }
        return "Unexisting String!";
    }
}

#endif