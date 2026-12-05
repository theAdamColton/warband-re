// Simple_trigger_list::read, kept out of mob_kind.h on purpose: mission_object_kind.h
// includes mob_kind.h and must keep the out-of-line call to read() that the
// original binary has, so the definition lives in a header that TU never sees.

#ifndef WBRE_SIMPLE_TRIGGER_LIST_H
#define WBRE_SIMPLE_TRIGGER_LIST_H

#include "mob_kind.h"

// WBRE_EQUIV _ZN19Simple_trigger_list4readER12rglIO_StreamPKci: identical read/free/new[]-cookie/
// init/read logic and offsets; only codegen differs (GCC keeps the running element offset in
// rbp vs the target's r12 and reloads the array pointer in the other register, rotates the
// deletion loop's element decrement to the loop bottom, and schedules the constructor's
// zero-stores around the rglString call differently; 525 vs 542 bytes).
inline int Simple_trigger_list::read(rglIO_Stream &stream, char const *name, int trigger_no)
{
    stream >> num_triggers;
    num_triggers += trigger_no;
    if (num_triggers > 0)
    {
        if (triggers)
        {
            int64_t count = *(int64_t *)((char *)triggers - 8);
            Simple_trigger *end = (Simple_trigger *)((char *)triggers + count * 0xc0);
            if (triggers != end)
            {
                Simple_trigger *p = end;
                do
                {
                    p--;
                    if (p->block.operations)
                        ::operator delete[](p->block.operations);
                    p->block.name.~rglString();
                } while (triggers != p);
            }
            ::operator delete[]((char *)triggers - 8);
            triggers = 0;
        }
        triggers = new Simple_trigger[num_triggers];
        for (int i = 0; i < num_triggers; i++)
        {
            Simple_trigger &trigger = triggers[i];
            trigger.timer.type = timer_type;
            trigger.timer.start_msec = rgl_cur_msec[timer_type];
            if (i < num_triggers - trigger_no)
                trigger.read(stream, name, i);
        }
    }
    return num_triggers - trigger_no;
}

#endif // WBRE_SIMPLE_TRIGGER_LIST_H
