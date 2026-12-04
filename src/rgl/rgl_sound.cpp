// rglSound.

#include <math.h>

#include "rgl_string.h"
#include "../../include/game_sounds.h"
#include "../../include/rgl_math.h"

class rglConfig
{
  public:
    char pad_0[0xe8];
    int m_at_0xe8; // 0xe8
};
extern rglConfig rgl_config;

class rglSound_manager
{
  public:
    int get_number_of_active_channels();
    rglMatrix_frame *get_listener_frame();
    void play_sound(int id, rglSound_properties const &props);
    void play_sound(rglString const &name, rglSound_properties const &props);
};
extern rglSound_manager rgl_sound_manager;

class rglSound
{
  public:
    rglSound();
    float get_volume() const;
    int get_culture() const;
    float get_frequency() const;
    float get_priority() const;
    float get_duration() const;
    int get_num_sample_points() const;
    void play_sound(rglSound_properties *props) const;

  private:
    int id;                // 0x00
    int flags;             // 0x04: bits 4-7 priority, bits 8-11 volume (0 = default 10), bits 12-15 culture
    float duration;        // 0x08 seconds
    char pad_c[4];         // 0x0c
    rglString name;        // 0x10
    float frequency;       // 0xa8
    int num_sample_points; // 0xac
};

rglSound::rglSound()
{
    id = -1;
    flags = 0;
    duration = 0.0f;
    num_sample_points = 0;
}

float rglSound::get_volume() const
{
    int v = (flags & 0xf00) >> 8;
    if (v == 0)
        v = 10;
    return v * (1.0f / 15.0f);
}

int rglSound::get_culture() const
{
    return (flags & 0xff000) >> 12;
}

float rglSound::get_priority() const
{
    int p = (flags & 0xf0) >> 4;
    if (__builtin_expect(p, 0))
        return (float)p * 0.0625f;
    return 0.3125f;
}

float rglSound::get_frequency() const
{
    return frequency;
}

float rglSound::get_duration() const
{
    return duration;
}

int rglSound::get_num_sample_points() const
{
    return num_sample_points;
}

// WBRE_EQUIV _ZNK8rglSound10play_soundEP19rglSound_properties: same logic; GCC schedules ratio before the attenuation branch and allocates the rounding/clamp temporaries differently
void rglSound::play_sound(rglSound_properties *props) const
{
    if (rgl_config.m_at_0xe8)
        return;

    int volume = 1;
    props->m_c |= flags;
    if ((props->m_c & 3) == 0)
    {
        rglMatrix_frame *frame = rgl_sound_manager.get_listener_frame();
        rglVec3 pos = *(rglVec3 *)&props->m_10;
        rglVec3 diff = frame->o - pos;
        float distance = sqrtf(diff.y * diff.y + diff.x * diff.x + diff.z * diff.z);

        int priority = (flags & 0xf0) >> 4;
        float scale;
        if (priority == 0)
        {
            scale = 0.5758984f;
        }
        else
        {
            scale = (float)priority * 0.0625f;
            scale = scale * scale * 0.47f + 0.53f;
        }
        float ratio = 3.5f / (distance + 3.5f);
        float value = (1.0f - scale * ratio) * 255.0f;
        float whole = floorf(value);
        int rounded = (int)whole;
        if (value - whole > 0.5f)
            rounded = (int)whole + 1;

        if (rounded <= 1)
            volume = 2;
        else if (rounded > 255)
            volume = 255;
        else
            volume = rounded;
    }

    if (rgl_sound_manager.get_number_of_active_channels() > 99 && volume > 209)
        return;

    props->m_24 = volume;

    if (id >= 0)
        rgl_sound_manager.play_sound(id, *props);
    else if (name.get_length() > 0)
        rgl_sound_manager.play_sound(name, *props);
}
