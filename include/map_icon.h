// Map_icon: one module map-icon record; only the mesh name at 0xa0 is needed by
// the tableau spawner.

#ifndef WBRE_MAP_ICON_H
#define WBRE_MAP_ICON_H

#include "../src/rgl/rgl_string.h"

class Map_icon
{
  public:
    char pad_0[0xa0];            // 0x00
    rglString mesh;              // 0xa0
    char pad_138[0x168 - 0x138]; // 0x138
};

extern Map_icon map_icons[];

#endif
