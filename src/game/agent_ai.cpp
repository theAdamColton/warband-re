// Agent AI perception helpers. The original keeps these in a separate
// translation unit from agent.cpp: here the skeleton/frame helpers are
// inlined, while agent.cpp calls them out of line.

#include "../../include/agent.h"
#include "../../include/mission.h"
#include "../../include/rgl_skeleton_frames.h"
#include "../rgl/rgl_capsule.h"
#include "../rgl/rgl_scene.h"

class rglIntersection;
int rgl_intersect_bodies(rglBody_part const *a, rglBody_part const *b, int count, rglIntersection *out);

// Body that blocked the most recent agent_is_visible line-of-sight check.
static rglBody_part *last_sight_blocker;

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

// Whether this agent can see agent agent_no: within 300 m, the line from our
// eye to the other's head not crossing obstacle, roughly in front of us (or
// very close), and not blocked by the scene. Records the blocking body in the
// other agent's cache entry.
// WBRE_WIP _ZN5Agent16agent_is_visibleEiP12rglBody_part: same size; only register allocation differs (dir.x/dir.z swapped, one je encoded long in the target). equiv.py places the file-static last_sight_blocker at our own .bss address, not the target's 0x44df100, so the pointer passed to check_point_can_see_point mismatches
bool Agent::agent_is_visible(int agent_no, rglBody_part *obstacle)
{
    Agent &other = cur_mission->agents[agent_no];
    float dy = other.position.y - position.y;
    float dx = other.position.x - position.x;
    float dz = other.position.z - position.z;
    if (dy * dy + dx * dx + dz * dz <= 90000.0f)
    {
        if (input == 0 || other.input == 0)
            return false;
        rglVec3 eye, dir;
        get_ai_eye(eye, dir);
        rglVec3 head = other.input->frame.transform_to_parent(other.input->skeleton->bones[9].frame.o);
        head.z += 0.2f;
        rglVec3 to;
        to.x = head.x - eye.x;
        to.y = head.y - eye.y;
        to.z = head.z - eye.z;
        float dist = to.normalize();
        rglVec3 look = dir;
        if (obstacle)
        {
            rglCapsule ray(eye, head, 0.01f);
            if (rgl_intersect_bodies(&ray, obstacle, 0, 0))
                return false;
        }
        if (to.x * look.x + to.y * look.y + to.z * look.z > -0.3f || dist < 2.0f)
        {
            bool visible =
                cur_mission->scene->check_point_can_see_point(eye, head, 400.0f, &last_sight_blocker) != 0;
            int idx = -1;
            for (int i = 0; i < num_ai_cache; i++)
            {
                if (ai_cache[i].agent_no == agent_no)
                {
                    idx = i;
                    break;
                }
            }
            if (idx != -1)
                ai_cache[idx].blocker = last_sight_blocker;
            return visible;
        }
    }
    return false;
}
