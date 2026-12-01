// rglSound.

#include "rgl_string.h"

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

  private:
    int id;         // 0x00
    int flags;      // 0x04: bits 4-7 priority, bits 8-11 volume (0 = default 10), bits 12-15 culture
    float duration; // 0x08 seconds
    char pad_c[4];  // 0x0c
    rglString name; // 0x10
    char pad_40[0xa8 - 0x40]; // 0x40
    float frequency;          // 0xa8
    int num_sample_points;    // 0xac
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

float rglSound::get_frequency() const
{
    return frequency;
}

// get_priority: 4.7.3 codegen (branch layout diverges under 5.4.0); left
// undefined (declared in the class above).

float rglSound::get_duration() const
{
    return duration;
}

int rglSound::get_num_sample_points() const
{
    return num_sample_points;
}
