// Agent animation-difference helpers (see include/agent.h for the class layout).

#include "../../include/agent.h"

#include <math.h>

// The rotation that carries the animation's bone orientation onto the current
// pose: samples the bone's animated frame, builds the rotation that turns the
// bone's rest axis (f_f8) into the animated one, and returns the larger of
// the two "1 - trace" style differences against the pose frame.
// WBRE_EQUIV _ZN5Agent25get_bone_rotation_to_poseERKiRK8Anim_recRKf: identical
// calls (get_object_bone_frame_in_anim, setup_frames, acosf, sincosf, sqrtf),
// constants, thresholds and operation order; the target keeps the skeleton
// pointer in callee-saved rbp across setup_frames() and computes the bone
// address twice (once per copy of the pointer), while ours uses one chain;
// only register allocation, frame layout (0x90 vs 0xa8) and block scheduling
// differ
float Agent::get_bone_rotation_to_pose(int const &bone_no, Anim_rec const &anim, float const &dt)
{
    rglAnim_spec const *spec = reinterpret_cast<rglAnim_spec const *>(anim.data + 0x18);
    rglMatrix_frame anim_frame = input->skeleton->get_object_bone_frame_in_anim(spec, bone_no, dt);
    rglSkeleton *skel = input->skeleton;
    if (!skel->frames_valid)
    {
        skel->setup_frames();
        skel = input->skeleton;
    }
    rglBone &b = skel->bones[bone_no];
    rglMatrix_frame const &pose = b.frame;
    float rsx = pose.rot_s.x;
    float rsy = pose.rot_s.y;
    float rsz = pose.rot_s.z;
    float rfx = pose.rot_f.x;
    float rfy = pose.rot_f.y;
    float rfz = pose.rot_f.z;
    float rux = pose.rot_u.x;
    float ruy = pose.rot_u.y;
    float ruz = pose.rot_u.z;
    float cosa = b.f_f8.x;

    float qa, qb, qc, qd, qe, qf;
    if (cosa > 0.9999999f || cosa < -0.99999f)
    {
        // The axis is (anti)parallel to x: no rotation to build.
        qa = 0.0f;
        qb = 1.0f;
        qc = 1.0f;
        qd = 0.0f;
        qe = 0.0f;
        qf = 0.0f;
    }
    else
    {
        float sin_v, cos_v;
        // The axis's y/z/w over the sine of the angle to x.
        float s = 1.0f - cosa * cosa;
        float div = 1.0f;
        if (s > 1e-5f)
        {
            float len = std::isnan(s) ? sqrtf(s) : sqrtf(s);
            div = len >= 1e-4f ? len : 1.0f;
        }
        float ay = b.f_f8.y / div;
        float az = b.f_f8.z / div;
        float aw = b.f_f8.w / div;
        float ang = acosf(cosa);
        float len2 = az * az + ay * ay + aw * aw;
        float len = std::isnan(len2) ? sqrtf(len2) : sqrtf(len2);
        if (len > 1e-10f)
        {
            float inv = 1.0f / len;
            ay *= inv;
            az *= inv;
            aw *= inv;
            sincosf((ang + ang) * 0.3f, &sin_v, &cos_v);
            float w1 = 1.0f - cos_v;
            qd = sin_v * az + ay * aw * w1;
            float t = az * aw * w1;
            qe = t - sin_v * ay;
            qa = ay * az * w1 - aw * sin_v;
            qc = aw * aw * w1 + cos_v;
            qb = w1 * az * az + cos_v;
            qf = t + sin_v * ay;
        }
        else
        {
            // Degenerate axis: the rotation collapses onto the z axis.
            sincosf((ang + ang) * 0.3f, &sin_v, &cos_v);
            float w1 = 1.0f - cos_v;
            qb = cos_v + w1;
            float t = w1 * 0.0f;
            qc = cos_v + t;
            qe = t - sin_v * 0.0f;
            qd = sin_v + t;
            qf = 0.0f * sin_v + t;
            qa = qe;
        }
    }

    float d1 = 1.0f - ((rsy * qd + rfy * qe + ruy * qc) * anim_frame.rot_u.y +
                       (rsx * qd + rfx * qe + rux * qc) * anim_frame.rot_u.x +
                       (qd * rsz + qe * rfz + qc * ruz) * anim_frame.rot_u.z);
    float d2 = 1.0f - ((qa * rsz + qb * rfz + ruz * qf) * anim_frame.rot_f.z +
                       ((rfy * qb + rsy * qa + ruy * qf) * anim_frame.rot_f.y +
                        (rsx * qa + rfx * qb + rux * qf) * anim_frame.rot_f.x));
    return d1 < d2 ? d2 : d1;
}