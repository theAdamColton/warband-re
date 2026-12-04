// rglBone out-of-line methods.

#include "rgl_entity.h"

#include "../../include/agent.h"

// Default bone state: empty attach lists, no physics body, unit-scale joint
// defaults and the -1000 collision sentinels.
rglBone::rglBone()
{
    f_230 = 0;
    num_children = 0;
    parent = 0;
    children = 0;
    f_f8.x = 1.0f;
    f_f8.y = 0.0f;
    f_f8.z = 0.0f;
    f_f8.w = 0.0f;
    f_238 = 1.0f;
    f_23c = 1.0f;
    f_108.x = 0.0f;
    f_108.y = 0.0f;
    f_108.z = 0.0f;
    entity = 0;
    f_148 = 0;
    f_118.rot_s.x = 1.0f;
    f_118.rot_s.y = 0.0f;
    f_118.rot_s.z = 0.0f;
    f_118.rot_f.x = 0.0f;
    f_118.rot_f.y = 1.0f;
    f_118.rot_f.z = 0.0f;
    f_118.rot_u.x = 0.0f;
    f_118.rot_u.y = 0.0f;
    f_118.rot_u.z = 1.0f;
    for (int i = 0; i < 2; i++)
    {
        f_170[i][0].x = 1.0f;
        f_170[i][0].y = 0.0f;
        f_170[i][0].z = 0.0f;
        f_170[i][0].w = 0.0f;
        f_1b0[i][0].x = 1.0f;
        f_1b0[i][0].y = 0.0f;
        f_1b0[i][0].z = 0.0f;
        f_1b0[i][0].w = 0.0f;
        joint_limits[2 * i] = -1000;
        f_170[i][1].x = 1.0f;
        f_170[i][1].y = 0.0f;
        f_170[i][1].z = 0.0f;
        f_170[i][1].w = 0.0f;
        f_1b0[i][1].x = 1.0f;
        f_1b0[i][1].y = 0.0f;
        f_1b0[i][1].z = 0.0f;
        f_1b0[i][1].w = 0.0f;
        joint_limits[2 * i + 1] = -1000;
        f_160[i] = 0;
    }
}