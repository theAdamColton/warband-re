// Reconstructed Missile (part of the rgl framework; the full object carries a
// vtable and _rgl_construct_obj). Only `missile_length` is byte-matched: it
// reads the `missile_len` int (offset 0xcf0) of the global `item_kinds` entry
// selected by Missile's own `item_id` (offset 0x2050) and casts it to float.
// The class is reconstructed non-polymorphic - `missile_length` never touches
// the vtable, so no virtual layout is needed to reproduce it. The remaining
// methods (destructor, _rgl_construct_obj, stick_make_invisible, velocity /
// trajectory accessors) are left undefined.

#ifndef WBRE_MISSILE_H
#define WBRE_MISSILE_H

#include "item.h" // Item_kind, item_kinds

class Missile
{
  public:
    float missile_length();
    void stick_make_invisible();

  private:
    char pad[0x2050];
    int item_id; // 0x2050
    char pad_tail[0x40];
};

#endif
