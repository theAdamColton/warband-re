// Reconstructed Faction: an rglString (base class, 0x98 bytes) with an
// rglString at 0xa0, a dynamic rglString array (begin/end pointers at
// 0x348/0x350), a pointer to delete at 0x368, and 16 inline rglStrings
// from 0x3c0 to 0xd40.

#ifndef WBRE_FACTION_H
#define WBRE_FACTION_H

#include "../src/rgl/rgl_string.h"

class Faction : public rglString
{
  public:
    ~Faction();

  private:
    char pad_98[0xa0 - 0x98];     // 0x098
    char string_a0_storage[0x98]; // 0x0a0 (rglString storage)
    char pad_138[0x348 - 0x138];
    rglString *array_begin; // 0x348
    rglString *array_end;   // 0x350
    char pad_358[0x368 - 0x358];
    void *ptr_368; // 0x368
    char pad_370[0x3c0 - 0x370];
    char strings_3c0_storage[16 * 0x98]; // 0x3c0..0xd40
};

#endif
