// Scene-prop kinds (module scene_props) as the mission sees them: each kind
// carries its simple triggers. Only the members agents use are named.

#ifndef WBRE_MOB_KIND_H
#define WBRE_MOB_KIND_H

#include <cstdint>

#include "simple_trigger.h"

// A list of simple (event id -> consequence) triggers; 0x18 bytes. The trigger
// array is a raw new[] allocation with the count in the 8-byte header before it.
// read() is only declared here and defined in simple_trigger_list.h so that
// TUs including just this header (e.g. mission_object_kind.h) keep the
// out-of-line call the original binary has.
class Simple_trigger_list
{
  public:
    ~Simple_trigger_list();
    int read(rglIO_Stream &stream, char const *name, int trigger_no);
    void tick(int event);

    int num_triggers;         // 0x00
    char pad_4[0x8 - 0x4];    // 0x04
    Simple_trigger *triggers; // 0x08 array (count at -8)
    int timer_type;           // 0x10 clock the trigger timers run on
};

#include "../src/rgl/rgl_string.h"

// WBRE_EQUIV _ZN19Simple_trigger_listD1Ev: identical delete-loop logic and offsets; only codegen differs
// (GCC hoists the loop-exit compare above the ~rglString call and schedules the epilogue pops differently).
// WBRE_EQUIV _ZN19Simple_trigger_listD2Ev: same body as D1 (alias in the target).
inline Simple_trigger_list::~Simple_trigger_list()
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
    }
}

// One scene-prop kind; 0x118 bytes.
struct Mob_kind
{
    rglString name;               // 0x000
    unsigned char flags_98;       // 0x098
    unsigned char flags_99;       // 0x099 bit 0x40 invisible outside edit mode
    unsigned char flags_9a;       // 0x09a bit 0x08: missiles do not stick into props of this kind
    char pad_9b[0x100 - 0x9b];    // 0x09b
    Simple_trigger_list triggers; // 0x100
};

extern Mob_kind *mob_kinds;
extern int num_mob_kinds;

#endif
