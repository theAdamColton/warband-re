// Scene-prop kinds (module scene_props) as the mission sees them: each kind
// carries its simple triggers. Only the members agents use are named.

#ifndef WBRE_MOB_KIND_H
#define WBRE_MOB_KIND_H

// A list of simple (event id -> consequence) triggers; 0x18 bytes.
class Simple_trigger_list
{
  public:
    void tick(int event);

    char pad_0[0x18]; // 0x00
};

#include "../src/rgl/rgl_string.h"

// One scene-prop kind; 0x118 bytes.
struct Mob_kind
{
    rglString name;               // 0x000
    char pad_98[0x100 - 0x98];    // 0x098
    Simple_trigger_list triggers; // 0x100
};

extern Mob_kind *mob_kinds;
extern int num_mob_kinds;

#endif
