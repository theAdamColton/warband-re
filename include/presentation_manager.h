// Presentation_manager: owns a heap-allocated array of 0xC0-byte items (the
// item count lives in the 8-byte allocation header before the array). Each
// item has a name string and a heap-allocated array of 0xC0-byte records
// (record count likewise in its allocation header); each record owns a
// buffer and a name string.

#ifndef WBRE_PRESENTATION_MANAGER_H
#define WBRE_PRESENTATION_MANAGER_H

#include <cstdint>

#include "../src/rgl/rgl_string.h"

// One 0xC0-byte record: an owned buffer and a name string.
struct Presentation_record
{
    char pad_0[8];     // 0x00
    void *m_8;         // 0x08 owned buffer (operator delete[])
    char pad_10[8];    // 0x10
    rglString m_18;    // 0x18
    char pad_b0[0x10]; // 0xb0
};

// One 0xC0-byte item: a name string and an array of records.
struct Presentation_item
{
    rglString m_0;             // 0x00
    char pad_98[0xa8 - 0x98];  // 0x98
    Presentation_record *m_a8; // 0xa8 record array (count at -8)
    char pad_b0[0x10];         // 0xb0
};

class Presentation_manager
{
  public:
    // WBRE_EQUIV _ZN20Presentation_managerD1Ev: same destruction logic and loop shapes (post-decrement while,
    // peeled first check), but the target keeps `this` in r14 / end in r13 with a 5-push frame and walks the
    // record cursor with an explicit `sub rbx,0xc0`, while our GCC reuses r13 for `this`, needs a stack slot,
    // and folds the cursor decrement into the field offsets (197 vs 203 bytes).
    // WBRE_EQUIV _ZN20Presentation_managerD2Ev: same register allocation diff as D1 (shared destructor body).
    inline ~Presentation_manager()
    {
        if (items)
        {
            int64_t count = *(int64_t *)((char *)items - 8);
            Presentation_item *item = items + count;
            while (item-- != items)
            {
                Presentation_record *records = item->m_a8;
                if (records)
                {
                    int64_t record_count = *(int64_t *)((char *)records - 8);
                    Presentation_record *rec = records + record_count;
                    while (rec-- != records)
                    {
                        if (rec->m_8)
                            operator delete[](rec->m_8);
                        rec->m_18.~rglString();
                    }
                    operator delete[]((char *)records - 8);
                }
                item->m_0.~rglString();
            }
            operator delete[]((char *)items - 8);
        }
    }

    Presentation_item *items; // 0x00 item array (count at -8)
    char pad_8[0x14 - 0x8];   // 0x08
    int field_14;             // 0x14 current presentation index, -1 = none
    int field_18;             // 0x18 current presentation index, -1 = none
    int field_1c;             // 0x1c current multiplayer presentation index, -1 = none
    int field_20;             // 0x20
    int field_24;             // 0x24
};

extern Presentation_manager presentation_manager;

#endif