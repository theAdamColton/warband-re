// Reconstructed Missile (part of the rgl framework). The class is polymorphic
// with a vtable at offset 0; `item_id` sits at absolute offset 0x2050 from
// `this` (shared with the non-polymorphic layout used by missile_length).

#ifndef WBRE_MISSILE_H
#define WBRE_MISSILE_H

#include "item.h" // Item_kind, item_kinds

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
    void stick_make_invisible();
    void update_entity_frame();

  private:
    char pad_08[0x14];         // 0x08-0x1b
    char f_1c;                 // 0x1c
    char pad_1d[3];            // 0x1d-0x1f
    int f_20;                  // 0x20
    char pad_24[0x1FFC];       // 0x24-0x201f
    unsigned long long f_2020; // 0x2020
    char pad_2028[0x20];       // 0x2028-0x2047
    int f_2048;                // 0x2048
    char pad_204c[4];          // 0x204c-0x204f
    int item_id;               // 0x2050
    int f_2054;                // 0x2054
    int f_2058;                // 0x2058
    int f_205c;                // 0x205c
    char pad_2060[12];         // 0x2060-0x206b
    int f_206c;                // 0x206c
    char pad_tail[0x24];       // 0x2070-0x2093
};

#endif
