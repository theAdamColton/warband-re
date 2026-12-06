// Reconstructed RagDollWorldData (0x48 bytes): a per-ragdoll physics record.
// The two vectors at 0x10 and 0x28 hold the constraint/body lists; they are
// default-member-initialised to empty (the target's create_new_world builds its
// local with zeroed vectors). Their
// storage is released by the (out-of-line, weak) destructor, bodies first,
// then constraints. The float at 0x00 and the int at 0x40 are copied by the
// target's create_new_world() but never written before the copy, so they stay
// uninitialised here as in the target.

#ifndef WBRE_RAGDOLL_WORLD_DATA_H
#define WBRE_RAGDOLL_WORLD_DATA_H

#include <vector>

class hkpRigidBody;

struct RagDollWorldData
{
    float f_0;                            // 0x00 (uninitialised in the target)
    int state;                            // 0x04
    void *system;                         // 0x08
    std::vector<void *> constraints{};    // 0x10 (zero-initialised by the default ctor, as in the target)
    std::vector<hkpRigidBody *> bodies{}; // 0x28 (zero-initialised by the default ctor, as in the target)
    int f_40;                             // 0x40 (uninitialised in the target)
    char pad_44[4];                       // 0x44
};

#endif