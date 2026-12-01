// Reconstructed Mission (the running scene) and its scene-prop instances:
// the members the script interpreter reads, at their absolute offsets. Pads
// stand in for the rest of each class (including vtables).

#ifndef WBRE_MISSION_H
#define WBRE_MISSION_H

#include "agent.h"
#include "rgl_containers.h"

// A scene-prop instance placed in the mission; 0x2b8 bytes.
class Mission_object
{
  public:
    char pad_0[0x08];            // 0x000 (vtable)
    int valid;                   // 0x008 slot in use (rglStable_vector)
    char pad_c[0x1b4 - 0x0c];    // 0x00c
    int meta_type;               // 0x1b4 mission object type (scene prop = 0)
    int sub_kind_no;             // 0x1b8 scene prop kind
    char pad_1bc[0x2b8 - 0x1bc]; // 0x1bc
};

class Mission
{
  public:
    char pad_0[0x08];                                 // 0x0000
    rglStable_vector<Agent> agents;                   // 0x0008
    char pad_40[0xd990 - 0x40];                       // 0x0040
    rglStable_vector<Mission_object> mission_objects; // 0xd990
};

extern Mission *cur_mission;

#endif
