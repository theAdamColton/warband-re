// Reconstructed Missile (part of the rgl framework). The class is polymorphic
// with a vtable at offset 0; `item_id` sits at absolute offset 0x2050 from
// `this` (shared with the non-polymorphic layout used by missile_length).

#ifndef WBRE_MISSILE_H
#define WBRE_MISSILE_H

#include "item.h"     // Item_kind, item_kinds
#include "rgl_math.h" // rglVec3

namespace rgl
{
class Capsule;
}

class Missile
{
  public:
    virtual ~Missile() {}
    virtual void _rgl_construct_obj()
    {
        f_1c = 0;
        f_2020 = 0;
        f_205c = 0;
        item_id = -1;
        f_2048 = -1;
        f_206c = 0;
    }
    float missile_length();
    rglVec3 get_movement_dir() const;
    rglVec3 get_velocity_vec() const;
    rglMatrix_frame get_missile_rotation_frame() const;
    void get_trajectory_capsule(class rglCapsule &c, rglVec3 const &dir);
    void stick_make_invisible();
    void update_entity_frame();

  private:
    friend class Mission;

    char pad_08[0x0c];              // 0x08-0x13
    int f_14;                       // 0x14
    int f_18;                       // 0x18
    char f_1c;                      // 0x1c
    char pad_1d[3];                 // 0x1d-0x1f
    int f_20;                       // 0x20
    char pad_24[0x80 - 0x24];       // 0x24-0x7f
    rglVec3 f_80;                   // 0x80
    float f_90;                     // 0x90
    float f_94;                     // 0x94
    float f_98;                     // 0x98
    char pad_9c[4];                 // 0x9c-0x9f
    unsigned long long f_a0;        // 0xa0
    unsigned long long f_a8;        // 0xa8
    rglVec3 f_b0;                   // 0xb0
    char pad_c0[0x20];              // 0xc0-0xdf
    rglVec3 positions[500];         // 0xe0-0x201f
    unsigned long long f_2020;      // 0x2020
    char pad_2028[4];               // 0x2028-0x202b
    int f_202c;                     // 0x202c
    float f_2030;                   // 0x2030
    char pad_2034[0x2048 - 0x2034]; // 0x2034-0x2047
    int f_2048;                     // 0x2048
    int f_204c;                     // 0x204c
    int item_id;                    // 0x2050
    int f_2054;                     // 0x2054
    int f_2058;                     // 0x2058
    int f_205c;                     // 0x205c
    char pad_2060[12];              // 0x2060-0x206b
    int f_206c;                     // 0x206c
    char pad_tail[0xa0];            // 0x2070-0x210f (sizeof(Missile) = 0x2110)
};

#endif
