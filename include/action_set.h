// Action_set: owns a heap-allocated array of 0x148-byte entries (the entry
// count lives in the 8-byte allocation header before the array). Each entry
// holds a name string, an owned buffer, and a second string.

#ifndef WBRE_ACTION_SET_H
#define WBRE_ACTION_SET_H

#include <cstdint>

#include "../src/rgl/rgl_string.h"

class Action_set
{
  public:
    // WBRE_EQUIV _ZN10Action_setD1Ev: same release loop and offsets; only GCC codegen differs
    // (prologue placement around the null check, r12/rbp assignment, 5-byte nop padding, 117 vs 122 bytes).
    // WBRE_EQUIV _ZN10Action_setD2Ev: shared destructor body, same diff as D1.
    inline ~Action_set()
    {
        char *entries = (char *)m_0;
        if (entries)
        {
            int64_t count = *(int64_t *)(entries - 8);
            char *end = entries + count * 0x148;
            if (end != entries)
            {
                char *p = end;
                do
                {
                    p -= 0x148;
                    void *owned = *(void **)(p + 0x98);
                    if (owned)
                        ::operator delete[](owned);
                    ((rglString *)(p + 0xa8))->~rglString();
                    ((rglString *)p)->~rglString();
                } while (m_0 != p);
            }
            ::operator delete[](entries - 8);
        }
    }

    char *m_0; // 0x00 entry array (count at -8)
};

#endif