// Trigger_list: owns a heap-allocated array of 0x190-byte entries (the entry
// count lives in the 8-byte allocation header before the array). Each entry
// holds an owned buffer with a string after it, twice.

#ifndef WBRE_TRIGGER_LIST_H
#define WBRE_TRIGGER_LIST_H

#include <cstdint>

#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_string.h"
#include "trigger.h"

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

    // WBRE_EQUIV _ZN12Trigger_list4readER12rglIO_StreamPKc: same deletion, new[] cookie and
    // per-entry initialisation; GCC only differs in saved argument registers, the store order
    // of Statement_block's zeroed fields and the array-new induction variable (639 vs 633B).
    void read(rglIO_Stream &stream, char const *name)
    {
        stream >> m_0;
        if (m_8)
        {
            delete[] (Trigger *)m_8;
            m_8 = 0;
        }
        m_8 = (char *)new Trigger[m_0];
        for (int i = 0; i < m_0; i++)
        {
            Trigger *trigger = (Trigger *)m_8 + i;
            trigger->check_timer_type = m_10;
            trigger->delay_timer_type = m_10;
            trigger->rearm_timer_type = m_10;
            trigger->check_msec = rgl_cur_msec[m_10];
            trigger->delay_msec = rgl_cur_msec[m_10];
            trigger->rearm_msec = rgl_cur_msec[m_10];
            trigger->read(stream, name, i);
        }
    }

    // WBRE_EQUIV _ZN12Trigger_list10load_stateER12rglIO_Stream: identical reads, overflow check and
    // dummy-trigger drain path; GCC differs only in loop induction (i vs byte offset) and
    // register allocation (618 vs 637B).
    void load_state(rglIO_Stream &stream)
    {
        int count;
        stream >> count;
        if (m_0 < count)
            rgl_error("Load error: Number of triggers in file: %d, exceeds %d", count, m_0);
        for (int i = 0; i < count; i++)
        {
            if (m_0 > i)
            {
                Trigger *trigger = (Trigger *)((char *)m_8 + i * 0x190);
                stream >> trigger->status;
                stream >> trigger->check_msec;
                stream >> trigger->delay_msec;
                stream >> trigger->rearm_msec;
            }
            else
            {
                // Entries past the loaded list still consume their state so the
                // stream stays in sync.
                Trigger trigger;
                stream >> trigger.status;
                stream >> trigger.check_msec;
                stream >> trigger.delay_msec;
                stream >> trigger.rearm_msec;
            }
        }
    }

    int m_0;   // 0x00 number of triggers
    int m_4;   // 0x04
    char *m_8; // 0x08 entry array (count at -8)
    int m_10;  // 0x10 timer type
};

#endif