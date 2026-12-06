// Map_icon: one module map-icon record; the name/mesh strings and the simple
// triggers carried by each icon.

#ifndef WBRE_MAP_ICON_H
#define WBRE_MAP_ICON_H

#include "../src/rgl/rgl_string.h"
#include "mob_kind.h"

class Map_icon
{
  public:
    // WBRE_EQUIV _ZN8Map_iconD1Ev: identical trigger-array teardown + ~rglString(mesh) + tail
    // ~rglString(name); only codegen differs (GCC keeps `this` in rbp vs the target's r12 and
    // schedules the loop-entry compare/move differently; 121 vs 125 bytes).
    // WBRE_EQUIV _ZN8Map_iconD2Ev: same body as D1 (alias in the target).
    ~Map_icon() {}

    rglString name;               // 0x000 (0x98 bytes)
    char pad_98[0xa0 - 0x98];     // 0x098
    rglString mesh;               // 0x0a0 (0x98 bytes)
    char pad_138[0x150 - 0x138];  // 0x138
    Simple_trigger_list triggers; // 0x150
};

static_assert(sizeof(Map_icon) == 0x168, "Map_icon size");

extern Map_icon map_icons[];

#endif // WBRE_MAP_ICON_H
