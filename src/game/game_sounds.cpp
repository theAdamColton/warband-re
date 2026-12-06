// Game_sounds: a sound-playing subsystem that maps sound codes to sound ids
// through an embedded array at offset 0x10.

#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_io.h"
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

// One sound loaded from a module's sound file: a name, a flags int, and up to
// 32 samples (sound ids, plus a per-sample parameter when the sound code is a
// multi-sample variant).
class Game_sound
{
  public:
    void read(rglIO_Stream &stream, const int &id);

  private:
    rglString m_name;       // 0x00
    int m_98;               // 0x98
    int m_sounds[32];       // 0x9c sound ids
    unsigned int m_11c[32]; // 0x11c per-sample parameters
    int m_num_samples;      // 0x19c
};

void Game_sound::read(rglIO_Stream &stream, const int &id)
{
    stream >> m_name;
    stream >> m_98;
    stream >> m_num_samples;
    if (m_num_samples > 0x20)
        rgl_error("more than %d samples per sound.", 0x20);
    for (int i = 0; i < m_num_samples; i++)
    {
        if (id > 2)
        {
            stream >> m_sounds[i] >> m_11c[i];
        }
        else
        {
            stream >> m_sounds[i];
        }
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
    void read_sound(rglIO_Stream &stream, rglString const &name, int const &id);
};

extern rglSound_manager rgl_sound_manager;
extern unsigned int vc_rand_seed;

// WBRE_EQUIV _ZN11Game_sounds13play_sound_noEiP19rglSound_propertiesRKi: identical guards, count loop, k-th-match random selection and id<=0 shortcut; GCC differs only in codegen: different loop rotation/registers, a duplicated random-pick block instead of a shared one, the k=0 zeroing hoisted before the num_matches branch, and cmp operand order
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
                // index doubles as the pick counter: each matching sample
                // decrements it and the counter landing on -1 selects that
                // sample (a k of 0 when there are <= 1 matches, so the first
                // match wins).
                index = 0;
                if (num_matches > 1)
                {
                    vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
                    index = (int)((vc_rand_seed >> 16) & 0x7fff) % num_matches;
                }
                for (int i = 0; i < count; i++)
                {
                    unsigned char code = entry->m_codes[i].code;
                    if (code == 0 || code == id)
                    {
                        if (--index == -1)
                        {
                            index = i;
                            break;
                        }
                    }
                }
            }
            else if (count == 1)
            {
                index = 0;
            }
            else
            {
                vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
                index = (int)((vc_rand_seed >> 16) & 0x7fff) % count;
            }

            int sound_no = entry->m_sounds[index];
            props->m_8 = sound_no;
            rgl_sound_manager.get_sound(sound_no)->play_sound(props);
        }
    }
}

// The 130 sound codes the module sound file may define, in code order.
static const char *snd_code_names[] = {
    "snd_click",
    "snd_gong",
    "snd_quest_taken",
    "snd_quest_completed",
    "snd_quest_succeeded",
    "snd_quest_concluded",
    "snd_quest_failed",
    "snd_quest_cancelled",
    "snd_rain",
    "snd_money_paid",
    "snd_money_received",
    "snd_sword_clash_1",
    "snd_sword_clash_2",
    "snd_sword_clash_3",
    "snd_sword_swing",
    "snd_footstep_grass",
    "snd_footstep_wood",
    "snd_footstep_water",
    "snd_footstep_horse",
    "snd_footstep_horse_1b",
    "snd_footstep_horse_1f",
    "snd_footstep_horse_2b",
    "snd_footstep_horse_2f",
    "snd_footstep_horse_3b",
    "snd_footstep_horse_3f",
    "snd_footstep_horse_4b",
    "snd_footstep_horse_4f",
    "snd_footstep_horse_5b",
    "snd_footstep_horse_5f",
    "snd_jump_begin",
    "snd_jump_end",
    "snd_jump_begin_water",
    "snd_jump_end_water",
    "snd_horse_jump_begin",
    "snd_horse_jump_end",
    "snd_horse_jump_begin_water",
    "snd_horse_jump_end_water",
    "snd_release_bow",
    "snd_release_crossbow",
    "snd_throw_javelin",
    "snd_throw_axe",
    "snd_throw_knife",
    "snd_throw_stone",
    "snd_reload_crossbow",
    "snd_reload_crossbow_continue",
    "snd_pull_bow",
    "snd_pull_arrow",
    "snd_arrow_pass_by",
    "snd_bolt_pass_by",
    "snd_javelin_pass_by",
    "snd_stone_pass_by",
    "snd_axe_pass_by",
    "snd_knife_pass_by",
    "snd_bullet_pass_by",
    "snd_incoming_arrow_hit_ground",
    "snd_incoming_bolt_hit_ground",
    "snd_incoming_javelin_hit_ground",
    "snd_incoming_stone_hit_ground",
    "snd_incoming_axe_hit_ground",
    "snd_incoming_knife_hit_ground",
    "snd_incoming_bullet_hit_ground",
    "snd_outgoing_arrow_hit_ground",
    "snd_outgoing_bolt_hit_ground",
    "snd_outgoing_javelin_hit_ground",
    "snd_outgoing_stone_hit_ground",
    "snd_outgoing_axe_hit_ground",
    "snd_outgoing_knife_hit_ground",
    "snd_outgoing_bullet_hit_ground",
    "snd_draw_sword",
    "snd_put_back_sword",
    "snd_draw_greatsword",
    "snd_put_back_greatsword",
    "snd_draw_axe",
    "snd_put_back_axe",
    "snd_draw_greataxe",
    "snd_put_back_greataxe",
    "snd_draw_spear",
    "snd_put_back_spear",
    "snd_draw_crossbow",
    "snd_put_back_crossbow",
    "snd_draw_revolver",
    "snd_put_back_revolver",
    "snd_draw_dagger",
    "snd_put_back_dagger",
    "snd_draw_bow",
    "snd_put_back_bow",
    "snd_draw_shield",
    "snd_put_back_shield",
    "snd_draw_other",
    "snd_put_back_other",
    "snd_body_fall_small",
    "snd_body_fall_big",
    "snd_horse_body_fall_begin",
    "snd_horse_body_fall_end",
    "snd_shield_broken",
    "snd_hide",
    "snd_unhide",
    "snd_neigh",
    "snd_gallop",
    "snd_battle",
    "snd_arrow_hit_body",
    "snd_blunt_hit",
    "snd_player_hit_by_arrow",
    "snd_horse_walk",
    "snd_horse_trot",
    "snd_horse_canter",
    "snd_horse_gallop",
    "snd_horse_breath",
    "snd_horse_snort",
    "snd_block_fist",
    "snd_hit_wood_wood",
    "snd_hit_metal_metal",
    "snd_hit_wood_metal",
    "snd_shield_hit_wood_wood",
    "snd_shield_hit_metal_metal",
    "snd_shield_hit_wood_metal",
    "snd_shield_hit_metal_wood",
    "snd_metal_hit_low_armor_low_damage",
    "snd_metal_hit_low_armor_high_damage",
    "snd_metal_hit_high_armor_low_damage",
    "snd_metal_hit_high_armor_high_damage",
    "snd_wooden_hit_low_armor_low_damage",
    "snd_wooden_hit_low_armor_high_damage",
    "snd_wooden_hit_high_armor_low_damage",
    "snd_wooden_hit_high_armor_high_damage",
    "snd_mp_arrow_hit_target",
    "snd_release_crossbow_medium",
    "snd_release_crossbow_far",
    "snd_bullet_hit_body",
    "snd_player_hit_by_bullet",
};

// Maps each of the 130 sound codes to the index of the sound entry with that
// name in the loaded module data; unmapped codes get -1 and a log warning.
// WBRE_EQUIV _ZN11Game_sounds20setup_sound_code_mapEv: same names, comparison order, writes, and warning; GCC 5.4 nests the k/i loops differently than the target's peeled first iteration with a stack-held dst/table pointer pair (loop structure and register allocation only)
void Game_sounds::setup_sound_code_map()
{
    for (int k = 0; k < 130; k++)
    {
        const char *name = snd_code_names[k];
        int found = -1;
        for (int i = 0; i < m_0; i++)
        {
            if (m_8[i].m_string == name)
            {
                found = i;
                break;
            }
        }
        if (found < 0)
        {
            rgl_log << "WARNING: UNABLE TO MAP SOUND CODE: " << name << "\n";
            sound_array[k] = -1;
        }
        else
        {
            sound_array[k] = found;
        }
    }
}

// Loads a module's sound file: a variant count, the variants themselves, then
// the sound entries and the code map built from their names.
void Game_sounds::read(rglIO_Stream &stream, const int &id, int, const rglString &name)
{
    if (m_8)
    {
        delete[] m_8;
        m_8 = nullptr;
    }

    int num_variants;
    stream >> num_variants;
    rglString unused_name;
    for (int i = 0; i < num_variants; i++)
        rgl_sound_manager.read_sound(stream, name, id);

    stream >> m_0;
    m_8 = new sound_entry[m_0];
    for (int i = 0; i < m_0; i++)
        ((Game_sound *)&m_8[i])->read(stream, id);

    setup_sound_code_map();
}
