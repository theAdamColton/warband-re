// Missile out-of-line (global) method. See include/missile.h for the layout
// (item_id @ 0x2050) and include/item.h for the shared item_kinds table.

#include "../../include/missile.h"

float Missile::missile_length()
{
    if (item_id < 0)
        return 0.8f;
    return (float)item_kinds[item_id].missile_len * 0.01f;
}
