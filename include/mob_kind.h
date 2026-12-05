// Scene-prop kinds (module scene_props) as the mission sees them: each kind
// carries its simple triggers. Only the members agents use are named.

#ifndef WBRE_MOB_KIND_H
#define WBRE_MOB_KIND_H

#include "simple_trigger.h"

// A list of simple (event id -> consequence) triggers; 0x10 bytes.
class Simple_trigger_list
{
  public:
    void read(rglIO_Stream &stream, char const *name, int trigger_no);
    void tick(int event);

    int num_triggers;         // 0x00
    char pad_4[0x8 - 0x4];    // 0x04
    Simple_trigger *triggers; // 0x08
};

#include "../src/rgl/rgl_string.h"

// One scene-prop kind; 0x118 bytes.
struct Mob_kind
{
    rglString name;               // 0x000
    unsigned char flags_98;       // 0x098
    unsigned char flags_99;       // 0x099 bit 0x40 invisible outside edit mode
    char pad_9a[0x100 - 0x9a];    // 0x09a
    Simple_trigger_list triggers; // 0x100
    char pad_110[0x118 - 0x110];  // 0x110
};

extern Mob_kind *mob_kinds;
extern int num_mob_kinds;

#endif
