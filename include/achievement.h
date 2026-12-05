// Achievement: a single achievement entry. The destructor frees a heap
// pointer at offset 0xa8 and destroys the rglString member at offset 8.

#ifndef WBRE_ACHIEVEMENT_H
#define WBRE_ACHIEVEMENT_H

#include <cstddef>
#include <utility>

#include "../src/rgl/rgl_string.h"

class Achievement
{
  public:
    inline ~Achievement()
    {
        if (m_a8)
            ::operator delete(m_a8);
    }

    // WBRE_EQUIV _ZN11AchievementaSEOS_: identical field copies/swaps and old-pointer delete; only the cold delete block placement differs
    Achievement &operator=(Achievement &&o)
    {
        m_0 = o.m_0;
        m_8 = o.m_8;
        void *old = m_a8;
        m_a0 = o.m_a0;
        m_a1 = o.m_a1;
        m_b0 = 0;
        m_b8 = 0;
        m_a8 = 0;
        m_a4 = o.m_a4;
        m_a8 = o.m_a8;
        o.m_a8 = 0;
        std::swap(m_b0, o.m_b0);
        std::swap(m_b8, o.m_b8);
        if (old)
            ::operator delete(old);
        return *this;
    }

  private:
    int m_0;       // 0x00
    rglString m_8; // 0x08 (152 bytes, ends at 0xa0)
    bool m_a0;     // 0xa0
    bool m_a1;     // 0xa1
    int m_a4;      // 0xa4
    void *m_a8;    // 0xa8 heap-allocated, freed in destructor
    void *m_b0;    // 0xb0
    void *m_b8;    // 0xb8
};

#endif
