#include "../../include/face_generator.h"
#include "../../include/troop.h"
#include "../../include/mission.h"

// WBRE_EQUIV _ZN5Troop7set_ageEf: identical unpack/clamp/repack of the face code; only register allocation and a few
// instruction-scheduling choices differ
void Troop::set_age(float age)
{
    Face_instance &skin = face_gen.skins[face_gen.skins_index];

    unsigned long long mask6 = _rgl_two_to_the_power_table[6] - 1;
    unsigned long long mask3 = _rgl_two_to_the_power_table[3] - 1;
    unsigned long long header = face_keys[0];
    int item = (int)(header & mask6);
    int set = (int)((header >> 6) & mask6);
    int material = (int)((header >> 12) & mask6);
    int variant = (int)((header >> 18) & mask6);

    face_gen.field_4 = item - 1;
    face_gen.field_0 = set - 1;
    face_gen.material = material;
    face_gen.variant = variant;

    if (item - 1 >= skin.n_hair)
    {
        face_gen.field_4 = -1;
        item = 0;
    }
    if (set - 1 >= skin.n_beard)
    {
        face_gen.field_0 = -1;
        set = 0;
    }
    if (material >= skin.n_face_tex)
    {
        face_gen.material = 0;
        material = 0;
    }
    if (variant >= skin.n_hair_tex)
    {
        face_gen.variant = 0;
        variant = 0;
    }

    face_gen.scale_y = (float)(int)((header >> 24) & mask6) / 63.0f;
    face_gen.scale_x = (float)(int)((header >> 30) & mask6) / 63.0f;

    int num_faces = skin.num_faces;
    for (int i = 0; i < num_faces; ++i)
    {
        int shift = i * 3;
        int word = 1;
        if (shift >= 63)
        {
            word = 2;
            shift -= 63;
        }
        face_gen.weights[i] = (float)(int)((face_keys[word] >> shift) & mask3) / 7.0f;
    }

    int scale_bits;
    if (age < 0.0f)
    {
        face_gen.scale_x = 0.0f;
        scale_bits = 0;
    }
    else if (age < 1.0f)
    {
        face_gen.scale_x = age;
        scale_bits = (int)(age * 63.0f);
    }
    else
    {
        face_gen.scale_x = 1.0f;
        scale_bits = 63;
    }

    face_keys[1] = 0;
    face_keys[2] = 0;
    face_keys[3] = 0;

    face_keys[0] = (unsigned long long)item | ((unsigned long long)set << 6) |
                   ((unsigned long long)material << 12) | ((unsigned long long)variant << 18) |
                   ((unsigned long long)(int)(face_gen.scale_y * 63.0f) << 24) |
                   ((unsigned long long)scale_bits << 30);

    for (int i = 0; i < num_faces; ++i)
    {
        float value = face_gen.weights[i] * 7.0f;
        float whole = floorf(value);
        int packed = (int)whole;
        if (value - whole > 0.5f)
            ++packed;
        int shift = i * 3;
        int word = 1;
        if (shift >= 63)
        {
            word = 2;
            shift -= 63;
        }
        face_keys[word] |= (unsigned long long)packed << shift;
    }
}
