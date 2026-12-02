// Game_sounds: a sound-playing subsystem that maps sound codes to sound ids
// through an embedded array at offset 0x10.

#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_string.h"

struct rglSound_properties
{
    int *m_0; // 0x00 pointer to a struct whose first field is an int
};

class Game_sounds
{
  public:
    void play_sound_no(int sound_id, rglSound_properties *props, const int &id);
    void play_sound_code(int code, rglSound_properties *props, const int &id);

  private:
    char pad_0[0x10];   // 0x00
    int sound_array[1]; // 0x10 array of sound ids indexed by code
};

void Game_sounds::play_sound_code(int code, rglSound_properties *props, const int &id)
{
    if (rgl_config.m_at_0xe8 == 0)
    {
        play_sound_no(sound_array[code], props, id);
    }
    else
    {
        if (props->m_0)
            *props->m_0 = -1;
    }
}
