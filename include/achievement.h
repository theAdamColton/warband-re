// Achievement: a single achievement entry. The destructor frees a heap
// pointer at offset 0xa8 and destroys the rglString member at offset 8.

#ifndef WBRE_ACHIEVEMENT_H
#define WBRE_ACHIEVEMENT_H

#include "../src/rgl/rgl_string.h"

class Achievement
{
  public:
    ~Achievement();

  private:
    int m_0;        // 0x00
    rglString m_8;  // 0x08 (152 bytes, ends at 0xa0)
    char pad_a0[8]; // 0xa0..0xa8
    void *m_a8;     // 0xa8 heap-allocated, freed in destructor
};

#endif
