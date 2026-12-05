// Trigger_list: owns a heap-allocated array of 0x190-byte entries (the entry
// count lives in the 8-byte allocation header before the array). Each entry
// holds an owned buffer with a string after it, twice.

#ifndef WBRE_TRIGGER_LIST_H
#define WBRE_TRIGGER_LIST_H

#include <cstdint>

#include "../src/rgl/rgl_string.h"

class Trigger_list
{
  public:
    // WBRE_EQUIV _ZN12Trigger_listD1Ev: same release loop and offsets; only GCC codegen differs
    // (prologue placement around the null check, register allocation, end-computation lea chain, 133 vs 138 bytes).
    // WBRE_EQUIV _ZN12Trigger_listD2Ev: shared destructor body, same diff as D1.
    inline ~Trigger_list()
    {
        char *entries = (char *)m_8;
        if (entries)
        {
            int64_t count = *(int64_t *)(entries - 8);
            char *end = entries + count * 0x190;
            if (end != entries)
            {
                char *p = end;
                do
                {
                    p -= 0x190;
                    void *owned = *(void **)(p + 0xb8);
                    if (owned)
                        ::operator delete[](owned);
                    ((rglString *)(p + 0xc8))->~rglString();
                    void *owned2 = *(void **)(p + 0x10);
                    if (owned2)
                        ::operator delete[](owned2);
                    ((rglString *)(p + 0x20))->~rglString();
                } while (m_8 != p);
            }
            ::operator delete[](entries - 8);
        }
    }

    void *m_0; // 0x00
    char *m_8; // 0x08 entry array (count at -8)
};

#endif