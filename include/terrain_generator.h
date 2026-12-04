// Terrain_generator: the scene's terrain object. Reconstructed destructor;
// members listed at their absolute offsets (the object is ~16 MB).

#ifndef WBRE_TERRAIN_GENERATOR_H
#define WBRE_TERRAIN_GENERATOR_H

#include <cstddef>

#include "../src/rgl/rgl_string.h"

// A heap pointer freed (when non-null) by its owner's destruction.
class Terrain_owned_ptr
{
  public:
    inline ~Terrain_owned_ptr()
    {
        if (m_ptr)
            ::operator delete(m_ptr);
    }

    void *m_ptr; // heap-allocated, freed in destructor
};

// A counted heap buffer: the count is zeroed and the buffer freed on
// destruction.
class Terrain_counted_ptr
{
  public:
    inline ~Terrain_counted_ptr()
    {
        m_count = 0;
        if (m_ptr)
            ::operator delete(m_ptr);
    }

    int m_count; // 0x00 zeroed in destructor
    void *m_ptr; // 0x08 heap-allocated, freed in destructor
};

// One flora slot: a name string plus padding; 0xc0 bytes.
class Terrain_flora_slot
{
  public:
    rglString m_name; // 0x000
    char pad_98[0xc0 - 0x98];
};

class Terrain_generator
{
  public:
    // Members destroy in reverse declaration order: the owned pointers at
    // 0xfb8880/0xfb8868/0xfb8848, the string at 0xfb8768, the counted
    // buffers, then the flora slots from 0xb58 down to 0x18.
    inline ~Terrain_generator() {}

    char pad_0[0x18];                     // 0x00000
    Terrain_flora_slot m_18[15];          // 0x00018 flora name slots, ends 0xb58
    char pad_b58[0xf921b8 - 0xb58];       // 0x00b58
    Terrain_counted_ptr m_f921b8;         // 0xf921b8
    char pad_f921c8[0xf925d0 - 0xf921c8]; // 0xf921c8
    Terrain_counted_ptr m_f925d0;         // 0xf925d0
    char pad_f925e0[0xf929e8 - 0xf925e0]; // 0xf925e0
    Terrain_counted_ptr m_f929e8;         // 0xf929e8
    char pad_f929f8[0xf92e00 - 0xf929f8]; // 0xf929f8
    Terrain_counted_ptr m_f92e00;         // 0xf92e00
    char pad_f92e10[0xfb8768 - 0xf92e10]; // 0xf92e10
    rglString m_fb8768;                   // 0xfb8768
    char pad_fb8800[0xfb8848 - 0xfb8800]; // 0xfb8800
    Terrain_owned_ptr m_fb8848;           // 0xfb8848
    char pad_fb8850[0xfb8868 - 0xfb8850]; // 0xfb8850
    Terrain_owned_ptr m_fb8868;           // 0xfb8868
    char pad_fb8870[0xfb8880 - 0xfb8870]; // 0xfb8870
    Terrain_owned_ptr m_fb8880;           // 0xfb8880
};

#endif