// Game_sounds: plays sounds by code, mapping each code to a sound id through
// an embedded array at offset 0x10.

#ifndef WBRE_GAME_SOUNDS_H
#define WBRE_GAME_SOUNDS_H

#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_string.h"
#include "rgl_math.h"

// Per-play sound settings passed with a play request.
struct rglSound_properties
{
    rglSound_properties() : m_0(0), m_8(-1), m_10(0), m_14(0), m_18(0), m_20(1.0f), m_24(0)
    {
        m_c = 1;
    }

    // A sound played at a world position (m_10..0x1c hold the position).
    rglSound_properties(const rglVec3 &pos) : m_0(0), m_8(-1), m_c(0), m_20(1.0f), m_24(0)
    {
        *(rglVec3 *)&m_10 = pos;
    }

    int *m_0; // 0x00 receives -1 when sound is off
    int m_8;  // 0x08
    int m_c;  // 0x0c
    int m_10; // 0x10
    int m_14; // 0x14
    int m_18; // 0x18
    // 0x1c, never set by the constructor. It has to be an array: under the
    // stack protector the target shares this struct's stack slot with
    // rglString temporaries, which only same-class (array-holding) vars do.
    char pad_1c[4];
    float m_20; // 0x20
    int m_24;   // 0x24
};

// One sound code entry (char) paired with the corresponding sound id (int).
struct sound_code
{
    unsigned char code; // 0x00
    char pad_[3];       // 0x01
};

struct sound_entry
{
    rglString m_string;     // 0x00
    int m_98;               // 0x98 flags; bit 20: Agent::play_sound sends it to every player
    int m_sounds[32];       // 0x9c sound ids
    sound_code m_codes[32]; // 0x11c sound codes
    int m_num_codes;        // 0x19c
};

class Game_sounds
{
  public:
    Game_sounds();
    ~Game_sounds();
    void play_sound_no(int sound_id, rglSound_properties *props, const int &id);
    void play_sound_code(int code, rglSound_properties *props, const int &id);
    void setup_sound_code_map();
    void read(rglIO_Stream &stream, const int &id, int unused, const rglString &name);

  public:
    int m_0;              // 0x00
    sound_entry *m_8;     // 0x08
    int sound_array[130]; // 0x10 sound code to sound id mapping
    float m_floats[130];  // 0x218 sound parameters
};

extern Game_sounds game_sounds;

#endif
