// Multiplayer_profile: a saved multiplayer profile. Reconstructed; members
// at their absolute offsets.

#ifndef WBRE_MULTIPLAYER_PROFILE_H
#define WBRE_MULTIPLAYER_PROFILE_H

#include <cstddef>
#include <vector>

#include "../src/rgl/rgl_string.h"

// One profile entry; 0x348 bytes. The destructor frees the heap pointer at
// 0x328 first, then destroys the five rglString members in reverse order.
class Multiplayer_profile_entry
{
  public:
    inline ~Multiplayer_profile_entry()
    {
        if (m_328)
            ::operator delete(m_328);
    }

    rglString m_0;               // 0x000
    char pad_98[0x18];           // 0x098
    rglString m_b0;              // 0x0b0
    rglString m_148;             // 0x148
    rglString m_1e0;             // 0x1e0
    rglString m_278;             // 0x278
    char pad_310[0x18];          // 0x310
    void *m_328;                 // 0x328 heap-allocated, freed in destructor
    char pad_330[0x348 - 0x330]; // 0x330
};

class Multiplayer_profile
{
  public:
    // Destroys the vectors at 0xd8 then 0xc0, then the rglString at 0x0.
    inline ~Multiplayer_profile() {}

    rglString m_0;                               // 0x000
    char pad_98[0xc0 - 0x98];                    // 0x098
    std::vector<Multiplayer_profile_entry> m_c0; // 0x0c0
    std::vector<Multiplayer_profile_entry> m_d8; // 0x0d8
};

#endif