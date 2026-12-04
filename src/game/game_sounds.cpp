// Game_sounds: a sound-playing subsystem that maps sound codes to sound ids
// through an embedded array at offset 0x10.

#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_string.h"
#include "../../include/game_sounds.h"

struct Module_ini_options
{
    char pad_0[0x188];
    int field_188; // 0x188
};
extern Module_ini_options module_ini_options;

Game_sounds::Game_sounds()
{
    m_0 = 0;
    m_8 = nullptr;
    for (int i = 0; i < 130; i++)
        m_floats[i] = 30.0f;
    if (module_ini_options.field_188)
    {
        m_floats[38] = 300.0f;
        m_floats[127] = 200.0f;
        m_floats[128] = 70.0f;
    }
    else
    {
        m_floats[38] = 30.0f;
    }
    m_floats[100] = 70.0f;
    m_floats[102] = 100000.0f;
    m_floats[121] = 30.0f;
    m_floats[117] = 30.0f;
    m_floats[123] = 30.0f;
    m_floats[119] = 30.0f;
    m_floats[122] = 30.0f;
    m_floats[118] = 30.0f;
    m_floats[124] = 30.0f;
    m_floats[120] = 30.0f;
    m_floats[101] = 30.0f;
    m_floats[14] = 30.0f;
    m_floats[29] = 30.0f;
    m_floats[30] = 30.0f;
    m_floats[31] = 30.0f;
    m_floats[32] = 30.0f;
    m_floats[33] = 30.0f;
    m_floats[34] = 30.0f;
    m_floats[35] = 30.0f;
    m_floats[36] = 30.0f;
    m_floats[37] = 30.0f;
    m_floats[39] = 30.0f;
    m_floats[40] = 30.0f;
    m_floats[41] = 30.0f;
    m_floats[42] = 30.0f;
    m_floats[94] = 30.0f;
    m_floats[97] = 30.0f;
    m_floats[109] = 30.0f;
    m_floats[110] = 30.0f;
    m_floats[111] = 30.0f;
    m_floats[112] = 30.0f;
    m_floats[113] = 30.0f;
    m_floats[114] = 30.0f;
    m_floats[115] = 30.0f;
    m_floats[116] = 30.0f;
}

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

class rglSound
{
  public:
    void play_sound(rglSound_properties *props) const;
};

class rglSound_manager
{
  public:
    rglSound *get_sound(int const &id);
};

extern rglSound_manager rgl_sound_manager;
extern unsigned int vc_rand_seed;

// WBRE_WIP _ZN11Game_sounds13play_sound_noEiP19rglSound_propertiesRKi: same logic; GCC merges/orders the count and random-selection loops differently, giving a different register allocation and loop rotation [demoted seed=0x980233ad746623e: run #120 (m1:0x480062bc=1): call #0 differs: target=get_sound(b'\x00\x00\x80\xbf') vs ours=get_sound(b'\n\xd7\xa3<')]
void Game_sounds::play_sound_no(int sound_id, rglSound_properties *props, const int &id)
{
    if (props->m_0)
        *props->m_0 = -1;

    if (rgl_config.m_at_0xe8 == 0 && rgl_config.m_at_0x14 > 0.02f && sound_id >= 0 && sound_id < m_0)
    {
        sound_entry *entry = &m_8[sound_id];
        int count = entry->m_num_codes;
        if (count >= 1)
        {
            int index;
            if (id > 0)
            {
                int num_matches = 0;
                for (int i = 0; i < count; i++)
                {
                    unsigned char code = entry->m_codes[i].code;
                    if (code == 0 || code == id)
                        num_matches++;
                }

                if (num_matches <= 1)
                {
                    index = 0;
                }
                else
                {
                    vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
                    int k = (int)((vc_rand_seed >> 16) & 0x7fff) % num_matches;
                    for (int i = 0; i < count; i++)
                    {
                        unsigned char code = entry->m_codes[i].code;
                        if ((code == 0 || code == id) && k-- == 0)
                        {
                            k = i;
                            break;
                        }
                    }
                    index = k;
                }
            }
            else
            {
                if (count <= 1)
                {
                    index = 0;
                }
                else
                {
                    vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
                    index = (int)((vc_rand_seed >> 16) & 0x7fff) % count;
                }
            }

            int sound_no = entry->m_sounds[index];
            props->m_8 = sound_no;
            rgl_sound_manager.get_sound(sound_no)->play_sound(props);
        }
    }
}
