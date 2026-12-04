// Reconstructed Quest class. The destructor destroys rglString members in
// reverse declaration order, then frees the pointer at 0xd88 first.

#ifndef WBRE_QUEST_H
#define WBRE_QUEST_H

#include "../src/rgl/rgl_string.h"

class Quest
{
  public:
    ~Quest()
    {
        if (m_d88)
            operator delete(m_d88);
    }

    rglString m_0;
    rglString m_98;
    rglString m_130;
    rglString m_1c8;
    rglString m_260;
    unsigned char m_2f8; // 0x2f8 quest flags (bit 1: completed)
    char pad_2f9[0x300 - 0x2f9];
    rglString m_300;
    int m_398; // 0x398 quest state flags
    char pad_39c[0x3e0 - 0x39c];
    rglString m_3e0[16];
    char pad_d60[0xd88 - 0xd60];
    void *m_d88;
    char pad_d90[0xda0 - 0xd90];
};

#endif
