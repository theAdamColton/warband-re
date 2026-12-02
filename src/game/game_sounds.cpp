// Game_sounds: a sound-playing subsystem that maps sound codes to sound ids
// through an embedded array at offset 0x10.

#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_string.h"
#include "../../include/game_sounds.h"

Game_sounds::~Game_sounds()
{
    delete[] m_8;
}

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
