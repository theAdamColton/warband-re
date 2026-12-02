// The game's control bindings (game_keys): each control is bound to a
// primary and a secondary key, tested against the engine's rgl_keys.

#ifndef WBRE_GAME_KEYS_H
#define WBRE_GAME_KEYS_H

#include "../src/rgl/rgl_keys.h"
#include "../src/rgl/rgl_string.h"

class Game_keys
{
  public:
    ~Game_keys() {}

    int keys[104][2]; // 0x0 per control: primary and secondary key (-1: none); 0x340 bytes

    bool clicked(int control) const
    {
        bool result = false;
        for (int i = 0; i < 2; i++)
            if (rgl_keys.clicked(keys[control][i]))
                result = true;
        return result;
    }

    void get_control_assignment(int control, rglString &result, bool &out);
};

extern Game_keys game_keys;

#endif
