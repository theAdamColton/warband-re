// Pose-side helpers of Agent: how far one bone's current orientation is from
// the orientation the animation asks for.

#include "../../include/agent.h"
#include "../../include/rgl_math.h"

#include <math.h>

// The skeleton's bone-frame lookup: out of line in the engine, and its declared
// parameter list (see its symbol) does not cover the arguments its callers pass,
// so it is addressed by name.
extern "C" void _ZN11rglSkeleton29get_object_bone_frame_in_animEPK12rglAnim_specRKiRKf(
    rglMatrix_frame *pose, rglSkeleton *skel, Anim_rec_bone const *rec, int const *bone,
    float const *time); // 0xe1ff90

// How far bone `bone` is from the orientation its animation record asks for:
// the bone's rotation is taken out of its animation quaternion (the axis and
// the angle it turns by, 30 % of the full turn), turned into a rotation, and
// compared with the bone's current frame. The larger of the two rows' mismatch
// is returned.
// WBRE_EQUIV _ZN5Agent25get_bone_rotation_to_poseERKiRK8Anim_recRKf: same statements, calls and
// arithmetic order (same acosf/sincosf/sqrtf sequence, same products); the target keeps every
// intermediate in xmm registers and spills the frame floats around each call, while GCC keeps
// fewer values live (1330 vs 1722 bytes, different slot layout and block placement)
float Agent::get_bone_rotation_to_pose(int const &bone, Anim_rec const &rec, float const &time)
{
    rglMatrix_frame pose;
    rglSkeleton *skel = input->skeleton;
    _ZN11rglSkeleton29get_object_bone_frame_in_animEPK12rglAnim_specRKiRKf(&pose, skel, &rec.bone, &bone,
                                                                           &time);

    rglSkeleton *cur = input->skeleton;
    if (cur->frames_valid == 0)
        cur->setup_frames();

    rglBone *frame_bone = cur->bones + bone;
    rglBone *quat_bone = input->skeleton->bones + bone;

    rglMatrix_frame const &m = frame_bone->frame;
    rglVec3 const &turn = quat_bone->f_f8;

    // The two rows of the rotation the animation asks for.
    float r00, r01, r02, r10, r11, r12;

    float angle = turn.x;
    if (angle > 0.9999998807907104f || angle < -0.9999899864196777f)
    {
        // No turn: the identity rotation.
        r00 = 0.0f;
        r01 = 1.0f;
        r02 = 0.0f;
        r10 = 0.0f;
        r11 = 0.0f;
        r12 = 1.0f;
    }
    else
    {
        // The quaternion's axis, scaled so a turn of this size gives it length
        // one; a turn that small keeps the axis as it is.
        float one_minus = 1.0f - angle * angle;
        float scale = 1.0f;
        if (one_minus > 1e-5f)
        {
            float root = std::isnan(one_minus) ? sqrtf(one_minus) : sqrtf(one_minus);
            if (root >= 1e-4f)
                scale = root;
        }
        float axis_x = turn.y / scale;
        float axis_y = turn.z / scale;
        float axis_z = turn.w / scale;

        float half = acosf(angle);
        float length2 = axis_x * axis_x + axis_y * axis_y + axis_z * axis_z;
        float length = std::isnan(length2) ? sqrtf(length2) : sqrtf(length2);

        float cs, sn;
        if (length > 1e-10f)
        {
            float inv = 1.0f / length;
            float axis_ax = axis_x * inv;
            float axis_ay = axis_y * inv;
            float axis_az = axis_z * inv;

            sincosf((half + half) * 0.3f, &cs, &sn);
            float one_minus_cs = 1.0f - cs;
            r00 = (axis_ax * axis_ay) * one_minus_cs - axis_az * sn;
            r01 = (axis_ay * axis_ay) * one_minus_cs + cs;
            r02 = ((axis_ay * one_minus_cs) * axis_az) + (sn * axis_ax);
            r10 = (sn * axis_ay) + ((axis_ax * axis_az) * one_minus_cs);
            r11 = ((axis_ay * one_minus_cs) * axis_az) - (sn * axis_ax);
            r12 = (axis_az * axis_az) * one_minus_cs + cs;
        }
        else
        {
            // No axis: the turn happens about the bone's own axes alone.
            sincosf((half + half) * 0.3f, &cs, &sn);
            float one_minus_cs = 1.0f - cs;
            float zero = one_minus_cs * 0.0f;
            float empty = 0.0f * sn;
            r01 = cs + one_minus_cs;
            r12 = cs + zero;
            r00 = zero - empty;
            r11 = r00;
            r02 = empty + zero;
            r10 = sn + zero;
        }
    }

    // Each row against the columns of the bone's frame, then against the two
    // rows of the frame the animation asks for.
    float dx = m.rot_s.x * r00 + m.rot_f.x * r01 + m.rot_u.x * r02;
    float dy = m.rot_s.y * r00 + m.rot_f.y * r01 + m.rot_u.y * r02;
    float dz = m.rot_s.z * r00 + m.rot_f.z * r01 + m.rot_u.z * r02;
    float ex = m.rot_s.x * r10 + m.rot_f.x * r11 + m.rot_u.x * r12;
    float ey = m.rot_s.y * r10 + m.rot_f.y * r11 + m.rot_u.y * r12;
    float ez = m.rot_s.z * r10 + m.rot_f.z * r11 + m.rot_u.z * r12;

    float e1 = 1.0f - (pose.rot_f.x * dx + pose.rot_f.y * dy + pose.rot_f.z * dz);
    float e2 = 1.0f - (pose.rot_u.x * ex + pose.rot_u.y * ey + pose.rot_u.z * ez);

    return e1 > e2 ? e1 : e2;
}