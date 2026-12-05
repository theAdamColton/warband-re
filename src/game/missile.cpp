// Missile out-of-line (global) methods. See include/missile.h for the layout.

#include "../../include/missile.h"
#include "../../include/rgl_containers.h"

#include "../rgl/rgl_capsule.h"
#include "../../include/rgl_skeleton_frames.h"

template rglStable_vector<Missile>::~rglStable_vector();

// WBRE_EQUIV _ZNK7Missile16get_movement_dirEv: instruction scheduling/register allocation in the inlined normalize (x/y evaluation order, xmm4/xmm5)
rglVec3 Missile::get_movement_dir() const
{
    rglVec3 dir = (positions[f_18] - positions[f_14]) * 50.0f;
    dir.normalize();
    return dir;
}

// WBRE_EQUIV _ZNK7Missile16get_velocity_vecEv: semantically identical (positions[f_18]-positions[f_14]) * 50.0; GCC hoists the 50.0 rodata load before the address math (163 vs 166 bytes), pure instruction scheduling
rglVec3 Missile::get_velocity_vec() const
{
    return (positions[f_18] - positions[f_14]) * 50.0f;
}

float Missile::missile_length()
{
    if (item_id < 0)
        return 0.8f;
    return (float)item_kinds[item_id].missile_len * 0.01f;
}

// WBRE_EQUIV _ZN7Missile22get_trajectory_capsuleER10rglCapsuleRK7rglVec3: identical values/stores;
// the target keeps a stack canary and packs local_b.x/y into one 8-byte store (codegen only)
// path) while ours has no frame at all, and it packs local_b.x/y into one 8-byte store -- codegen only
// The collision capsule swept along the flight direction: its start point is
// f_a0, its end point the position plus direction * length, and the radius the
// missile's length scaled to world units.
void Missile::get_trajectory_capsule(rglCapsule &c, rglVec3 const &dir)
{
    float scale = missile_length();
    float ez = dir.z * scale + f_98;
    float ey = dir.y * scale + f_94;
    float ex = dir.x * scale + f_90;
    c.local_a = f_a0;
    c.radius = 0.01f;
    c.local_b.x = ex;
    c.local_b.y = ey;
    c.local_b.z = ez;
    c.local_b.w = 0.0f;
    c.refresh_min_max();
}

void Missile::stick_make_invisible()
{
    f_20 = 1;
    update_entity_frame();
}
