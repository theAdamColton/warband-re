// Key input: the engine's key state (rgl_keys) and the game's control
// bindings (game_keys), each control bound to a primary and a secondary key.

#ifndef WBRE_GAME_KEYS_H
#define WBRE_GAME_KEYS_H

// 0xc78 bytes.
class rglKeys
{
  public:
    int down[0x100];     // 0x000 key held this frame
    int was_down[0x100]; // 0x400 key held last frame
    char pad_800[0xc78 - 0x800];

    // Pressed this frame, not held last frame.
    bool clicked(int key) const
    {
        return key >= 0 && down[key] && !was_down[key];
    }
};

extern rglKeys rgl_keys;

class Game_keys
{
  public:
    int keys[104][2]; // 0x0 per control: primary and secondary key (-1: none); 0x340 bytes

    bool clicked(int control) const
    {
        bool result = false;
        for (int i = 0; i < 2; i++)
            if (rgl_keys.clicked(keys[control][i]))
                result = true;
        return result;
    }
};

extern Game_keys game_keys;

#endif
