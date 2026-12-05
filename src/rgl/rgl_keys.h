// rglKeys: keyboard state, one int per key code for this frame and the last.

#ifndef WBRE_RGL_KEYS_H
#define WBRE_RGL_KEYS_H

#include "rgl_string.h"

// 0xc78 bytes.
class rglKeys
{
  public:
    ~rglKeys()
    {
        if (m_at_0xc38)
            delete m_at_0xc38;
    }

    int down[0x100];             // 0x000 key held this frame
    int was_down[0x100];         // 0x400 key held last frame
    char pad_800[0xc00 - 0x800]; // 0x800
    float mouse_dx;              // 0xc00 mouse movement this frame
    float mouse_dy;              // 0xc04
    char pad_c08[0xc38 - 0xc08]; // 0xc08
    void *m_at_0xc38;            // 0xc38
    char pad_c40[0xc58 - 0xc40]; // 0xc40
    int mouse_wheel;             // 0xc58 wheel delta this frame (+-120)
    char pad_c5c[0xc78 - 0xc5c]; // 0xc5c

    rglString get_key_description(int key);

    int shorts_to_int(short &a, short &b);
    void int_to_shorts(int &a, short &b, short &c);

    // Pressed this frame, not held last frame.
    bool clicked(int key) const
    {
        return key >= 0 && down[key] && !was_down[key];
    }
};

extern rglKeys rgl_keys;

#endif
