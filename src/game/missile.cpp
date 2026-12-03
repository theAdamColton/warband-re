// Missile out-of-line (global) methods. See include/missile.h for the layout.

#include "../../include/missile.h"
#include "../../include/rgl_containers.h"

#include "../rgl/rgl_capsule.h"

template rglStable_vector<Missile>::~rglStable_vector();

float Missile::missile_length()
{
    if (item_id < 0)
        return 0.8f;
    return (float)item_kinds[item_id].missile_len * 0.01f;
}

void Missile::stick_make_invisible()
{
    f_20 = 1;
    update_entity_frame();
}
