// Reconstructed RagDollWorldData: two pointers at 0x10 and 0x28, both freed
// in the destructor.

#ifndef WBRE_RAGDOLL_WORLD_DATA_H
#define WBRE_RAGDOLL_WORLD_DATA_H

struct RagDollWorldData
{
    ~RagDollWorldData()
    {
        if (ptr_28)
            delete ptr_28;
        if (ptr_10)
            delete ptr_10;
    }

    char pad_0[0x10]; // 0x00
    void *ptr_10;     // 0x10
    char pad_18[0x28 - 0x18];
    void *ptr_28; // 0x28
};

#endif
