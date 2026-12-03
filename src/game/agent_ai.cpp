// Agent AI perception helpers. The original keeps these in a separate
// translation unit from agent.cpp: here the skeleton/frame helpers are
// inlined, while agent.cpp calls them out of line.

#include "../../include/agent.h"
#include "../../include/rgl_skeleton_frames.h"

// Eye position and look direction for AI visibility checks: a point 0.2
// along the head bone's forward axis, and the head's up axis, in world space.
// WBRE_EQUIV _ZNK5Agent10get_ai_eyeER7rglVec3S1_: register allocation in the inlined skeleton setup differs, 1829 vs 1745 bytes
void Agent::get_ai_eye(rglVec3 &pos, rglVec3 &dir) const
{
    rglSkeleton *sk = input->skeleton;
    if (!sk->frames_valid)
        sk->setup_frames();
    const rglMatrix_frame &head = sk->bones[9].frame;
    rglVec3 p;
    p.z = head.rot_f.z * 0.2f + head.o.z;
    p.y = head.rot_f.y * 0.2f + head.o.y;
    p.x = head.rot_f.x * 0.2f + head.o.x;
    pos = input->frame.transform_to_parent(p);
    dir = input->frame.rglMat3::transform_to_parent(head.rot_u);
    dir.normalize();
}
