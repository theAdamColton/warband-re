// rglKeys: keyboard state, one int per key code for this frame and the last.

#ifndef WBRE_RGL_KEYS_H
#define WBRE_RGL_KEYS_H

// 0xc78 bytes.
class rglKeys
{
  public:
    int down[0x100];     // 0x000 key held this frame
    int was_down[0x100]; // 0x400 key held last frame
    char pad_800[0xc78 - 0x800];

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
