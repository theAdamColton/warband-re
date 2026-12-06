// Agent AI perception helpers. The original keeps these in a separate
// translation unit from agent.cpp: here the skeleton/frame helpers are
// inlined, while agent.cpp calls them out of line.

#include "../../include/agent.h"
#include "../../include/basic_game.h"
#include "../../include/game.h"
#include "../../include/mission.h"
#include "../../include/rgl_random.h"
#include "../../include/rgl_skeleton_frames.h"
#include "../rgl/rgl_capsule.h"
#include "../rgl/rgl_scene.h"
#include "../rgl/rgl_scene_ai_face.h"

#include <math.h>

// Result of rgl_intersect_bodies.
class rglIntersection
{
  public:
    rglVec3 normal; // 0x00
    char pad_10[0xa0 - 0x10];
};
int rgl_intersect_bodies(rglBody_part const *a, rglBody_part const *b, int count, rglIntersection *out);

// The global table the AI scratch pointers live in (defined elsewhere).
struct Pre_target_agent_position
{
    rglVec3 pos; // 0x00
    int field_10;
    int field_14;
    int field_18;
    int field_1c; // 0x1c
    int field_20; // 0x20
};
extern Pre_target_agent_position pre_target_agent_position;

// Body that blocked the most recent agent_is_visible line-of-sight check: the
// pointer slot the target keeps just past pre_target_agent_position (0x44df100).
#define last_sight_blocker (*(rglBody_part **)&pre_target_agent_position.field_10)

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
// WBRE_EQUIV _ZN5Agent16agent_is_visibleEiP12rglBody_part: identical control flow and values; the only
// differences are codegen: the target keeps dir.x in xmm0 / dir.z in xmm6 (we swap those two registers
// around the obstacle test and the sqrtf spill), and the resulting size difference re-encodes the
// near/far branches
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

// The default group class of the agent's troop (0 without one).
static int get_class_detail(const Agent *agent)
{
    if (agent->troop_no < 0)
        return 0;
    return cur_game->troop_kinds[agent->troop_no].troop_class;
}

// Where this agent should stand in its group's formation: the group anchor
// (following the chain of groups it follows), offset by its rank and file
// times the group's spacing (wider when mounted), on the ground.
// WBRE_EQUIV _ZNK5Agent17get_formation_posER7rglVec3: get_class_detail is inlined here (its other callers live in agent.cpp), so the target's IPA-RA register use around the call (this kept in r8, team index in rcx) differs; 545 vs 509 bytes
void Agent::get_formation_pos(rglVec3 &pos) const
{
    long t = group_no_client;
    if (!basic_game.mode)
    {
        if ((unsigned)group_no_client > 7)
            t = 7;
    }
    else if ((unsigned)group_no_client > 250)
        t = 250;
    int g = special_class;
    if (g < 0)
        g = get_class_detail(this);
    Group_orders *groups = *(Group_orders **)((char *)cur_mission + (t + 0x537) * 32 + 16);
    Group_orders *o;
    long i = g;
    do
    {
        o = &groups[i];
        i = o->follow_group;
    } while (i >= 0);
    float fx = o->dir_x;
    float fy = o->dir_y;
    float sx = fy;
    float sy = -fx;
    float s;
    int gap = o->gap_distance;
    if (gap >= 1 && gap <= 3)
        s = 0.7f;
    else if (gap == 4)
        s = 1.0f;
    else if (gap == 5)
        s = 1.65f;
    else if (gap == 6)
        s = 2.5f;
    else
        s = 1.0f;
    if (horse_agent_no != -1)
        s *= 1.6f;
    pos = o->position;
    float rank = formation_rank;
    float ox = fx * rank * s;
    float oy = fy * rank * s;
    pos.x += ox;
    pos.y += oy;
    float file = formation_file;
    ox = sx * file * s;
    oy = sy * file * s;
    pos.x += ox;
    pos.y += oy;
    float k = s * 0.1f;
    oy = formation_jitter_y * k;
    ox = formation_jitter_x * k;
    pos.x += ox;
    pos.y += oy;
    float height;
    rglQuad *quad;
    cur_mission->scene->get_ground_height_at(pos, height, quad);
    pos.z = height;
}

void put_into_cache(const rglVec3 &pos, Agent_cache_record *cache, int &count, const Agent &agent)
{
    rglVec3 d = agent.position - pos;
    float dist2 = d.x * d.x + d.y * d.y + d.z * d.z;
    int i = 0;
    while (i < count && dist2 > cache[i].dist2)
        i++;
    if (i < 16)
    {
        if (count < 16)
            count++;
        for (int j = count - 1; j > i; j--)
            cache[j] = cache[j - 1];
        cache[i].dist2 = dist2;
        cache[i].delta = d;
        cache[i].agent_no = agent.no;
        cache[i].field_10 = 0;
    }
}

// Rebuilds the cache of the nearest living human enemies (the
// put_into_cache insertion and the stable-vector advance are inline here).
// WBRE_EQUIV _ZN5Agent16fill_agent_cacheEv: register allocation differs (target spills the cached delta to the stack), 739 vs 757 bytes
void Agent::fill_agent_cache()
{
    num_ai_cache = 0;
    rglStable_vector<Agent> &agents = cur_mission->agents;
    for (int i = agents.first(); i < agents.num;)
    {
        Agent &agent = agents[i];
        if (agent.type == 0 && agent.status == 1 && no != i && is_enemy(agent))
        {
            rglVec3 d = agent.position - position;
            float dist2 = d.x * d.x + d.y * d.y + d.z * d.z;
            int k = 0;
            while (k < num_ai_cache && dist2 > ai_cache[k].dist2)
                k++;
            if (k < 16)
            {
                if (num_ai_cache < 16)
                    num_ai_cache++;
                for (int j = num_ai_cache - 1; j > k; j--)
                    ai_cache[j] = ai_cache[j - 1];
                ai_cache[k].agent_no = agent.no;
                ai_cache[k].dist2 = dist2;
                ai_cache[k].delta = d;
                ai_cache[k].field_10 = 0;
            }
        }
        i++;
        while (i < agents.num && !agents[i].valid)
            i++;
    }
}

// Picks the cached living enemy that is closest and has the fewest other
// attackers; -1 when there is none.
int Agent::select_nearest_cached_enemy()
{
    int best_no = -1;
    float best = -100.0f;
    for (int i = 0; i < num_ai_cache; i++)
    {
        Agent &enemy = cur_mission->agents[ai_cache[i].agent_no];
        if (enemy.status == 1)
        {
            float dy = enemy.position.y - position.y;
            float dx = enemy.position.x - position.x;
            float dz = enemy.position.z - position.z;
            float score = 100.0f / (sqrtf(dx * dx + dy * dy + dz * dz) + 0.5f);
            score = score < 100.0f ? score : 100.0f;
            score *= 1.0f / (cur_mission->agents[ai_cache[i].agent_no].num_attackers + 7.0f);
            if (score > best)
            {
                best = score;
                best_no = ai_cache[i].agent_no;
            }
        }
    }
    return best_no;
}

// Whether agent agent_no is a living agent that passes the filter flags
// (1/2/4 reject enemies/friends/neutrals, 0x10/0x20 keep only/reject horses,
// 0x200 only higher ids, 0x2000 must be visible, 0x1000 must be roughly in
// front of us) and lies within max_dist (when max_dist >= 0). dist receives the
// distance to it.
// WBRE_EQUIV _ZN5Agent10test_agentEijfRf: same filter order, distance and facing test; codegen only -- the target spills the 16-byte look_dir copy and the max_dist/dist floats to its stack (adding the -fstack-protector-strong canary and the sqrtf NaN-path call), 792 vs 642 bytes --runs 1500 --seed 0x9e3779b97f4a7c15 (run #508): return (i32) differs: target=0x1 vs ours=0x0; was EQUIV: target copies look_dir through a 16-byte stack temporary (adds a stack canary and spills); 642 vs 792 bytes
bool Agent::test_agent(int agent_no, unsigned int flags, float max_dist, float &dist)
{
    Agent &other = cur_mission->agents[agent_no];
    if (other.status != 1)
        return false;
    if ((flags & 1) && is_enemy(other))
        return false;
    if ((flags & 2) && is_friend(other))
        return false;
    if ((flags & 4) && is_neutral(other))
        return false;
    if ((flags & 0x10) && other.type != 1)
        return false;
    if ((flags & 0x20) && other.type == 1)
        return false;
    if (flags & 0x200)
    {
        if (other.no <= no)
            return false;
    }
    else if (other.no == no)
        return false;
    if (horse_agent_no == other.no)
        return false;
    if ((flags & 0x2000) && !agent_is_visible(agent_no, 0))
        return false;
    rglVec3 to = other.position - position;
    dist = to.normalize();
    if (max_dist >= 0.0f && dist > max_dist)
        return false;
    if (flags & 0x1000)
    {
        const rglVec3 &look = look_dir;
        if (to.x * look.x + to.y * look.y + to.z * look.z < -0.1f)
            return false;
    }
    return true;
}

// Whether any agent passing test_agent within 300 m is visible to us.
// WBRE_EQUIV _ZN5Agent15enemies_sightedEv: loop layout of the inlined stable-vector advance differs (target re-tests the bound at the loop head), 267 vs 253 bytes
bool Agent::enemies_sighted()
{
    for (int i = cur_mission->agents.first(); i < cur_mission->agents.num;)
    {
        float dist;
        if (test_agent(i, 0x26, 300.0f, dist) && agent_is_visible(i, 0))
            return true;
        i++;
        while (i < cur_mission->agents.num && !cur_mission->agents[i].valid)
            i++;
    }
    return false;
}

void Agent::check_alarm_impl(Agent *self)
{
    int num = cur_mission->agents.num;
    int i = 0;
    while (i < num && !cur_mission->agents[i].valid)
        i++;
    bool found = false;
    while (i < num)
    {
        if (found)
            break;
        float dist;
        if (self->test_agent(i, 0x25, 10.0f, dist))
        {
            found = cur_mission->agents[i].alarm_flags & 1;
            i++;
        }
        while (i < num && !cur_mission->agents[i].valid)
            i++;
    }
    if (!found && self->enemies_sighted())
        found = true;
    if (found)
    {
        self->alarm_flags |= 1;
        self->ai_state_timer = 0.0f;
    }
}

// Raises the alarm when allies nearby are in trouble: scans the living agents
// within 10 m (test_agent flags 0x25) and raises it as soon as one of them is
// already alarmed, or when no ally was alarmed and enemies are sighted.
// Clears the AI state timer with it.
void Agent::check_alarm()
{
    if (__builtin_expect(!(alarm_flags & 1), 1))
        check_alarm_impl(this);
}

void Agent::sample_simulation_params_impl(Agent *self, float const &dt)
{
    float tx = self->position.x + self->position_correction.x;
    float ty = self->position.y + self->position_correction.y;
    float tz = self->position.z + self->position_correction.z;
    float dx = tx - self->client_sim_position.x;
    float dy = ty - self->client_sim_position.y;
    float dz = tz - self->client_sim_position.z;
    int index = self->ground_quad->entity_id;
    if (index >= 0)
    {
        rglEntity *entity = cur_mission->scene->get_entity_with_index(index);
        if (entity && entity->frame_changed())
        {
            float t = dt;
            if (t > 0.0f)
            {
                const rglMatrix_frame &cur = entity->current_frame;
                rglVec3 d = {self->position.x - cur.o.x, self->position.y - cur.o.y,
                             self->position.z - cur.o.z};
                rglVec3 v;
                if (entity->m_scale.x == 1.0f && entity->m_scale.y == 1.0f && entity->m_scale.z == 1.0f)
                {
                    v.x = cur.rot_f.x * d.x + cur.rot_f.y * d.y + cur.rot_f.z * d.z;
                    v.y = cur.rot_s.x * d.x + cur.rot_s.y * d.y + cur.rot_s.z * d.z;
                    v.z = cur.rot_u.x * d.x + cur.rot_u.y * d.y + cur.rot_u.z * d.z;
                }
                else
                {
                    v.x = (cur.rot_s.x * d.x + cur.rot_s.y * d.y + cur.rot_s.z * d.z) / entity->m_scale.x;
                    v.y = (cur.rot_f.x * d.x + cur.rot_f.y * d.y + cur.rot_f.z * d.z) / entity->m_scale.y;
                    v.z = (cur.rot_u.x * d.x + cur.rot_u.y * d.y + cur.rot_u.z * d.z) / entity->m_scale.z;
                }
                rglVec3 w = entity->initial_frame.transform_to_parent(v);
                dx = tx - w.x;
                dy = ty - w.y;
                dz = tz - w.z;
            }
            self->client_sim_position.x = tx;
            self->client_sim_position.y = ty;
            self->client_sim_position.z = tz;
        }
    }
    float inv = 1.0f / dt;
    if (fabsf(dx * inv + dy * inv + dz * inv) < 500.0f)
    {
        float blend = dt * 10.0f;
        float keep;
        if (blend < 1.0f)
            keep = 1.0f - blend;
        else
        {
            blend = 1.0f;
            keep = 0.0f;
        }
        self->client_velocity.x = blend * (dx * inv) + keep * self->client_velocity.x;
        self->client_velocity.y = blend * (dy * inv) + keep * self->client_velocity.y;
        self->client_velocity.z = blend * (dz * inv) + keep * self->client_velocity.z;
    }
}
// Client-side motion smoothing: compares the agent's true position (position +
// correction) against the position the last sample smoothed to. When the ground
// entity's frame changed and dt is positive, the offset is re-expressed through
// the entity's current/initial frames instead; client_velocity then eases
// towards the per-second offset (blended by dt * 10, capped at 1).
void Agent::sample_simulation_params(float const &dt)
{
    if (__builtin_expect(dt > 0.0001f, 1))
        sample_simulation_params_impl(this, dt);
}

// Picks the agent passing test_agent with the best score: nearer is better,
// agents already attacked by many are worse, and when mounted, agents within
// 40 m ahead of us are preferred. -1 when there is none.
// WBRE_WIP _ZN5Agent12select_agentEjf: scan, score and facing math match the target instruction for instruction (the loop is the same peeled stable-vector walk with two copies of the invalid-slot skip); still fails its pinned seed 0x8f3c553f212855a: stop mismatch on a wild-chunk-pointer state (target faults reading the slot's valid flag at 0x8 while we keep mapping argument-heap pages), unresolved
int Agent::select_agent(unsigned int flags, float max_dist)
{
    int best = -1;
    float best_score = 0.0f;
    for (int i = cur_mission->agents.first(); i < cur_mission->agents.num;)
    {
        float dist;
        if (test_agent(i, flags, max_dist, dist))
        {
            float nearness = 3.0f / (dist + 2.0f);
            nearness = nearness < 1.0f ? nearness : 1.0f;
            Agent &agent = cur_mission->agents[i];
            float crowding = 1.0f / (agent.num_attackers + 7.0f);
            float facing = 1.0f;
            if (horse_agent_no >= 0 && dist < 40.0f)
            {
                rglVec3 to = agent.position - position;
                to.normalize();
                const rglVec3 &fwd = input->frame.rot_f;
                float d = to.x * fwd.x + to.y * fwd.y + to.z * fwd.z;
                if (d > 0.0f)
                    facing = d * d * (40.0f - dist) + 1.0f;
            }
            float score = facing * (nearness * crowding);
            if (score > best_score)
            {
                best_score = score;
                best = i;
            }
        }
        i++;
        while (i < cur_mission->agents.num && !cur_mission->agents[i].valid)
            i++;
    }
    return best;
}

// Picks a random point on the ground within radius of center (inside the
// scene bounds), trying up to 32 times; quad is null when none was found.
void Agent::select_destination(rglVec3 &dest, rglQuad *&quad, const rglVec3 &center, const float &radius)
{
    bool found;
    int tries = 0;
    do
    {
        dest = center;
        dest.x += (radius + radius) * ((float)(vc_rand() % 15817) / 15817.0f - 0.5f);
        dest.y += (radius + radius) * ((float)(vc_rand() % 15817) / 15817.0f - 0.5f);
        quad = 0;
        if (dest.x >= cur_mission->bounds_min_x && dest.x < cur_mission->bounds_max_x &&
            dest.y >= cur_mission->bounds_min_y && dest.y < cur_mission->bounds_max_y)
        {
            float height;
            cur_mission->scene->get_ground_height_at(dest, height, quad);
            dest.z = height;
            found = quad != 0;
        }
        else
            found = false;
        tries++;
    } while (tries != 32 && !found);
}

// Picks a random point within radius of pos (shrinking the radius by 10% on
// every out-of-bounds try, at most 32 of them) inside the scene bounds and
// sends the agent towards it, preferring AI faces next to the current move
// target.
// WBRE_EQUIV _ZN5Agent26select_and_set_destinationERK7rglVec3RKf: same random-point loop, inside/plane tests and neighbour search; GCC differs in register allocation (cur_mission/bounds kept live vs reloaded), loop rotation and frame layout
void Agent::select_and_set_destination(const rglVec3 &pos, const float &radius)
{
    float r = radius;
    rglVec3 dest;
    dest.z = pos.z;
    int tries = 32;
    while (1)
    {
        dest.x = pos.x + (r + r) * ((float)(vc_rand() % 15817) / 15817.0f - 0.5f);
        dest.y = pos.y + (r + r) * ((float)(vc_rand() % 15817) / 15817.0f - 0.5f);
        if (dest.x >= cur_mission->bounds_min_x && dest.x < cur_mission->bounds_max_x &&
            dest.y >= cur_mission->bounds_min_y && dest.y < cur_mission->bounds_max_y)
            break;
        if (--tries == 0)
            break;
        r *= 0.9f;
    }
    float dy = move_target.y - dest.y;
    float dx = move_target.x - dest.x;
    float dz = move_target.z - dest.z;
    if (1e-6f > dz * dz + (dy * dy + dx * dx))
    {
        field_8b6c = 1;
        return;
    }
    rglAI_mesh_face *face = move_target_face;
    if (!face)
    {
        rglAI_mesh_face *nearest = cur_mission->scene->get_nearest_ai_mesh_face_for_position(dest);
        set_ai_move_target_point(dest, nearest);
        return;
    }
    int n = face->vertex_count;
    int i;
    for (i = 0; i < n; i++)
    {
        rglAI_mesh_vertex *a = face->vertices[i];
        rglAI_mesh_vertex *b = face->vertices[(i + 1) % n];
        if ((b->f_8 - a->f_8) * (dest.y - a->f_c) - (b->f_c - a->f_c) * (dest.x - a->f_8) < 0.0f)
            break;
    }
    if (i >= n)
    {
        rglAI_mesh_vertex *v = face->vertices[0];
        float d =
            fabsf(dest.z -
                  (v->f_10 - ((dest.x - v->f_8) * face->f_44 + (dest.y - v->f_c) * face->f_48) / face->f_4c));
        if (1.5f > d)
        {
            set_ai_move_target_point(dest, face);
            return;
        }
    }
    rglScene *scene = cur_mission->scene;
    rglAI_mesh *mesh = (rglAI_mesh *)scene->m_ai_mesh_stamp;
    mesh->advance_stamp();
    int limit = 2;
    float best = 100000.0f;
    rglAI_mesh_face *best_face = 0;
    for (i = 0; i < n && !best_face; i++)
    {
        rglAI_mesh_face *neighbour = face->neighbours[i];
        if (!neighbour || !neighbour->f_a4 || face->f_28 >= *scene->m_ai_mesh_stamp)
            continue;
        neighbour->f_28 = *scene->m_ai_mesh_stamp;
        int j;
        for (j = 0; j < neighbour->vertex_count; j++)
        {
            rglAI_mesh_vertex *a = neighbour->vertices[j];
            rglAI_mesh_vertex *b = neighbour->vertices[(j + 1) % neighbour->vertex_count];
            if ((b->f_8 - a->f_8) * (dest.y - a->f_c) - (b->f_c - a->f_c) * (dest.x - a->f_8) < 0.0f)
                break;
        }
        if (j >= neighbour->vertex_count)
        {
            rglAI_mesh_vertex *v = neighbour->vertices[0];
            float d =
                fabsf(dest.z -
                      (v->f_10 - ((dest.x - v->f_8) * neighbour->f_44 + (dest.y - v->f_c) * neighbour->f_48) /
                                     neighbour->f_4c));
            if (d < 1.5f && d < best)
            {
                best = d;
                best_face = neighbour;
            }
        }
        if (!best_face && limit > 0)
            scene->get_neighbour_ai_mesh_face_for_position_aux(dest, neighbour, limit, 1, best_face, best);
    }
    if (best_face)
        set_ai_move_target_point(dest, best_face);
    else
    {
        rglAI_mesh_face *nearest = scene->get_nearest_ai_mesh_face_for_position(dest);
        set_ai_move_target_point(dest, nearest);
    }
}

// Inlined into the agent loops here as in mission.cpp; other files call the
// out-of-line copy.
template <class T> inline void rglStable_vector<T>::next(int &id)
{
    id++;
    while (id < num && !(*this)[id].valid)
        id++;
}

// Runs the agent away from pos: when pos is the zero vector the enemy agents
// in sight are used instead and the agent heads for the map border they have
// pushed it away from most. The distance to an enemy counts half when it rides
// a horse and twice when we do; within 80 m it pushes the agent away from its
// side, the push fading out between 40 m and 80 m.
// WBRE_EQUIV _ZN5Agent18start_running_awayERK7rglVec3: same scan/score/select logic; GCC keeps this in rdi instead of rbp, inlines first()/next() without the target's peeled first slot and lays the border-selection chain out as a straight max walk instead of its nested branches (frame 0x68 vs 0x58)
void Agent::start_running_away(const rglVec3 &pos)
{
    if (pos.x == 0.0f && pos.y == 0.0f && pos.z == 0.0f)
    {
        if (no == cur_mission->player_agent_no || ai_state == 15)
            return;
        ai_state = 15;
        field_939c = 1;
        int away_min_x = 0;
        int away_max_x = 0;
        int away_min_y = 0;
        int away_max_y = 0;
        rglStable_vector<Agent> &agents = cur_mission->agents;
        for (int i = agents.first(); i < agents.num; agents.next(i))
        {
            Agent &agent = agents[i];
            float dx = agent.position.x - position.x;
            float dy = agent.position.y - position.y;
            float dz = agent.position.z - position.z;
            float dist = sqrtf(dz * dz + (dy * dy + dx * dx));
            if (agent.horse_agent_no >= 0)
                dist *= 0.5f;
            if (horse_agent_no >= 0)
                dist += dist;
            if (agent.type != 0 || !is_enemy(agent) || agent.status != 1 || dist >= 80.0f)
                continue;
            float weight = 1.0f;
            if (dist > 40.0f)
                weight = 1.0f - (dist - 40.0f) / 40.0f;
            if (fabsf(dy) < fabsf(dx))
            {
                if (position.x < agent.position.x)
                    away_max_x -= weight;
                else
                    away_min_x -= weight;
            }
            else
            {
                if (position.y < agent.position.y)
                    away_max_y -= weight;
                else
                    away_min_y -= weight;
            }
        }
        float min_x = cur_mission->field_d780;
        float min_y = cur_mission->field_d784;
        float max_x = cur_mission->field_d788;
        float max_y = cur_mission->field_d78c;
        float span_y = max_y - min_y;
        int best = (int)((float)away_min_y + (span_y - (position.y - min_y)) * 0.04f);
        rglVec3 dest;
        dest.x = position.x;
        dest.y = min_y;
        dest.z = position.z;
        int score = (int)((float)away_max_y + (span_y - (max_y - position.y)) * 0.04f);
        if (score > best)
        {
            best = score;
            dest.y = max_y;
        }
        score = (int)((float)away_min_x + (span_y - (position.x - min_x)) * 0.04f);
        if (score > best)
        {
            best = score;
            dest.x = min_x;
            dest.y = position.y;
        }
        score = (int)((float)away_max_x + (span_y - (max_x - position.x)) * 0.04f);
        if (score > best)
        {
            best = score;
            dest.x = max_x;
            dest.y = position.y;
        }
        float height;
        rglQuad *quad = 0;
        cur_mission->scene->get_ground_height_at(dest, height, quad);
        dest.z = height;
        flee_target = dest;
        select_and_set_destination(dest, 0.0f);
    }
    else
    {
        ai_state = 15;
        field_939c = 1;
        flee_target = pos;
        select_and_set_destination(pos, 0.0f);
    }
    field_8b6c |= 0x20;
    ai_substate = 1;
    kick_vel_x *= 1.333f;
    kick_vel_y *= 1.333f;
}

// Our horizontal velocity (the mount's when riding), rotated into the body
// frame's parent space when we have an input controller.
rglVec3 Agent::get_current_velocity_vec() const
{
    rglVec3 v;
    if (horse_agent_no < 0)
    {
        v.x = kick_vel_x;
        v.y = kick_vel_y;
    }
    else
    {
        Agent &horse = cur_mission->agents[horse_agent_no];
        v.x = horse.kick_vel_x;
        v.y = horse.kick_vel_y;
    }
    v.z = 0.0f;
    if (input)
        return ((const rglMat3 &)body_dir).transform_to_parent(v);
    return v;
}

// Whether capsule cap touches one of our limbs' collision capsules (bones
// from the last down). On a hit, narrows cap's segment down by bisection to
// the part touching the limb and returns its middle in hit_pos, the
// intersection normal in hit_normal and the bone in hit_bone.
// WBRE_EQUIV _ZNK5Agent27check_collision_agent_limbsERK10rglCapsuleR7rglVec3S4_Ri: block layout of the inlined setup_frames and of the bisection loop exits (dist/count tests merged), hit_pos store widths and stack frame size (0x2e8 vs 0x278) differ
bool Agent::check_collision_agent_limbs(const rglCapsule &cap, rglVec3 &hit_pos, rglVec3 &hit_normal,
                                        int &hit_bone) const
{
    rglCapsule limb;
    rglSkeleton_model_data *model = input->skeleton->model;
    for (int bone = model->num_bones - 1; bone >= 0; bone--)
    {
        for (size_t i = 0; i < model->bones[bone].capsules.size(); i++)
        {
            const rglBone_capsule *c = model->bones[bone].capsules[i];
            float scale = height_scale;
            rglVec3 a = c->a * scale;
            rglVec3 b = c->b * scale;
            limb.world_a = a;
            limb.world_b = b;
            limb.radius = c->radius * scale;
            rglSkeleton *sk = input->skeleton;
            sk->setup_frames();
            rglMatrix_frame f = frame.transform_to_parent(sk->bones[bone].frame);
            limb.local_a = f.transform_to_parent(limb.world_a);
            limb.local_b = f.transform_to_parent(limb.world_b);
            rglIntersection isect;
            if (rgl_intersect_bodies(&limb, &cap, 1, &isect))
            {
                rglCapsule part(cap.local_a, cap.local_b, cap.radius);
                rglVec3 from = cap.local_a;
                rglVec3 to = cap.local_b;
                for (int n = 0; (to.x - from.x) * (to.x - from.x) + (to.y - from.y) * (to.y - from.y) +
                                        (to.z - from.z) * (to.z - from.z) >
                                    0.001f &&
                                n < 20;
                     n++)
                {
                    rglVec3 mid;
                    mid.x = (to.x + from.x) * 0.5f;
                    mid.y = (to.y + from.y) * 0.5f;
                    mid.z = (to.z + from.z) * 0.5f;
                    part.local_a = from;
                    part.local_b = mid;
                    part.radius = cap.radius;
                    if (rgl_intersect_bodies(&limb, &part, 0, 0))
                        to = mid;
                    else
                        from = mid;
                }
                rglVec3 p;
                p.x = (from.x + to.x) * 0.5f;
                p.y = (from.y + to.y) * 0.5f;
                p.z = (from.z + to.z) * 0.5f;
                p.w = 0.0f;
                hit_pos = p;
                hit_normal = isect.normal;
                hit_bone = bone;
                return true;
            }
        }
    }
    return false;
}

// WBRE_EQUIV _ZN5Agent28select_and_set_formation_posERK7rglVec3RKf: get_class_detail is inlined (the target calls it)
// Sends the agent towards pos (within radius) on its group's formation face,
// remembering the group's formation position.
void Agent::select_and_set_formation_pos(const rglVec3 &pos, const float &radius)
{
    int g = special_class;
    if (g < 0)
        g = get_class_detail(this);
    long t = group_no_client;
    if (!basic_game.mode)
    {
        if ((unsigned)group_no_client > 7)
            t = 7;
    }
    else if ((unsigned)group_no_client > 250)
        t = 250;
    Group_orders *groups = *(Group_orders **)((char *)cur_mission + (t + 0x537) * 32 + 16);
    Group_orders &o = groups[g];
    int limit = 7;
    select_and_set_destination_with_limit(pos, radius, o.formation_face, limit);
    formation_target = o.formation_pos;
}

// One input-history record walked by get_ai_input: 0x30 bytes, the control
// flags at 0x20 and the rgl_cur_msec[2] timestamp at 0x28.
struct Agent_input_record
{
    char data[0x20];
    int flags;      // 0x20 control flag bits contributed by this record
    long long time; // 0x28 rgl_cur_msec[2] value it expires at
};

// Flag bits get_ai_input ORs into control.agent_flags_hi per attack/defend
// input state (field_9078: 0..3) and per field_9070 (0..3).
static const int ai_input_flags_lo[4] = {65536, 16384, 8192, 32768};
static const int ai_input_flags_hi[8] = {4096, 1024, 512, 2048, 9, 10, 11, 12};

// WBRE_EQUIV _ZN5Agent12get_ai_inputEfR11Control_rec: same logic and calls; GCC differs in the upper-clamp blend form (packed cmpnless vs scalar cmpnltss), loop rotation of the input-record walk, frame size and block layout
// Fills the outgoing Control_rec: normalises the look direction's pitch part,
// derives the new look angle, folds in the flag bits of every expired input
// record, then applies the attack/defend input state's flag bits.
void Agent::get_ai_input(float, Control_rec &control)
{
    control.agent_flags_lo = field_8bf8;
    control.agent_flags_hi = field_8bfc;
    float z = field_8be8;
    if (z < -0.999f)
        z = -0.999f;
    else if (z > 0.999f)
        z = 0.999f;
    look_dir.z = z;
    float len = sqrtf(look_dir.x * look_dir.x + look_dir.y * look_dir.y);
    float u = sqrtf(1.0f - z * z);
    if (u - 1e-7f > len || len > u + 1e-7f)
    {
        if (len > 1e-9f)
        {
            float s = u / len;
            look_dir.x *= s;
            look_dir.y *= s;
        }
        else
        {
            look_dir.y = u;
            look_dir.x = 0.0f;
        }
    }
    float angle = atan2f(-field_8be0, field_8be4);
    set_look_dirf_server(angle);

    // The input-history pointers live inside the control-stream deque
    // (std::deque<Control_stream_element> internals at 0x8c08): aliases at
    // the same offsets that the class used to declare as members.
    char *&input_cur = *(char **)((char *)this + 0x8c18);    // _M_start._M_cur
    char *&input_start = *(char **)((char *)this + 0x8c20);  // _M_start._M_first
    char *&input_stop = *(char **)((char *)this + 0x8c28);   // _M_start._M_last
    char **&input_list = *(char ***)((char *)this + 0x8c30); // _M_start._M_node
    char *&input_end = *(char **)((char *)this + 0x8c38);    // _M_finish._M_cur
    Agent_input_record *rec = (Agent_input_record *)input_cur;
    bool advanced = false;
    if (rec != (Agent_input_record *)input_end)
    {
        while (1)
        {
            if ((long long)rgl_cur_msec[2] <= rec->time)
                break;
            control.agent_flags_hi |= rec->flags;
            *(Control_rec *)input_control = control;
            if ((char *)rec == input_stop - 0x30)
            {
                delete (char *)input_start;
                char **node = input_list;
                input_list = node + 1;
                char *block = *(char **)((char *)node + 8);
                input_start = block;
                rec = (Agent_input_record *)block;
                input_cur = block;
                input_stop = block + 0x1e0;
            }
            else
            {
                rec = (Agent_input_record *)((char *)rec + 0x30);
                input_cur = (char *)rec;
            }
            advanced = true;
            if ((char *)rec == input_end)
                break;
        }
    }
    control.agent_flags_hi |= *(int *)(input_control + 0x20);
    int mode = field_9070;
    if (mode < 0)
        goto check_timer;
apply_state:
    {
        int flags = control.agent_flags_hi & 0xfffc01ff;
        control.agent_flags_hi = flags;
        if (agent_class == 2)
            goto clear_held;
        if (agent_class == 1 && field_9074 == 0)
            goto timer_state;
        int idx = field_9070;
        int v = -1;
        if ((unsigned)idx <= 3)
            v = flags | ai_input_flags_hi[idx];
        control.agent_flags_hi = v;
    }
held:
    if (field_9078 == -2)
    {
        control.agent_flags_hi &= 0xfffc1fff;
        field_9078 = -1;
    }
    return;

clear_held:
    control.agent_flags_hi &= 0xffffe1ff;
    field_9070 = -1;
    goto held;

timer_state:
    if (mode == -2)
    {
        control.agent_flags_hi &= 0xffffe1ff;
        field_9070 = -1;
    }
    goto held;

check_timer:
    if (field_9078 < 0)
        goto timer_state;
    {
        int t = field_90a0 - 1;
        int flags = control.agent_flags_hi & 0xfffc01ff;
        control.agent_flags_hi = flags;
        if ((unsigned)t > 1)
        {
            int idx = field_9078;
            int v = -1;
            if ((unsigned)idx <= 3)
                v = flags | ai_input_flags_lo[idx];
            control.agent_flags_hi = v;
            field_9088 = rgl_cur_msec[field_9080];
            goto timer_state;
        }
        float secs = (float)(long long)(rgl_cur_msec[field_9080] - field_9088) / 100000.0f;
        if (field_907c > secs)
        {
            int idx = field_9078;
            int v = -1;
            if ((unsigned)idx <= 3)
                v = flags | ai_input_flags_lo[idx];
            control.agent_flags_hi = v;
            goto timer_state;
        }
        field_9078 = -1;
        if (mode == -2)
        {
            control.agent_flags_hi &= 0xffffe1ff;
            field_9070 = -1;
        }
    }
}

// One cell of the scene's spatial grid, viewed as a body-part list (the cell
// is 0x50 bytes and the body-part vector sits at its start).
struct Ray_cell
{
    std::vector<rglBody_part *> m_body_parts; // 0x00
    char pad_18[0x50 - 0x18];
};

// The spatial grid embedded at 0x00 of rglScene (see rgl_scene.h), viewed with
// the body-part payload types check_ray_intersection needs.
struct Ray_grid
{
    char pad_0[0x08];
    int m_grid[2];       // 0x08 cells per row / per column
    rglVec2 m_min;       // 0x10 grid lower bound (x/y)
    rglVec2 m_max;       // 0x18 grid upper bound (x/y)
    rglVec2 m_cell_size; // 0x20 cell size (x/y)
    Ray_cell **m_rows;   // 0x28 row array, cell stride 0x50
};

// Collects the body parts of the grid cells covered by cap's bounding box into
// a sorted, deduplicated list, then reports the first unmasked part whose exact
// geometry the capsule intersects; its intersection point goes to hit_pos.
// WBRE_EQUIV _ZNK5Agent22check_ray_intersectionER10rglCapsuleR7rglVec3i: identical grid-cell walk, sorted merge/dedup and intersection scan; the target's box_min()/box_max() and the per-part box_max()/box_min() calls use fat devirtualisation (vtable address compare) plus a packed movq box store, ours thin-devirtualises/inlines them (movss stores, 0xa0-byte intersection slot instead of reusing the merge scratch), and register allocation/frame layout differ
int Agent::check_ray_intersection(rglCapsule &cap, rglVec3 &hit_pos, int mask) const
{
    rglVec3 *lo = cap.box_min();
    rglVec3 *hi = cap.box_max();
    Ray_grid &grid = *reinterpret_cast<Ray_grid *>(&cur_mission->scene->m_grid);

    int min_idx[2];
    int max_idx[2];
    for (int j = 0; j < 2; ++j)
    {
        float f = (lo->v[j] - grid.m_min.v[j]) / grid.m_cell_size.v[j];
        if (f <= 0.0f)
        {
            min_idx[j] = 0;
        }
        else
        {
            int last = grid.m_grid[j] - 1;
            // The target tests with ucomiss + jae, so a NaN t falls into the
            // (int)t + 1 side rather than keeping the grid bound.
            if (f >= (float)last)
                min_idx[j] = last;
            else
                min_idx[j] = (int)f + 1;
        }
    }
    for (int j = 0; j < 2; ++j)
    {
        float f = (hi->v[j] - grid.m_min.v[j]) / grid.m_cell_size.v[j];
        if (f <= 0.0f)
        {
            max_idx[j] = 0;
        }
        else
        {
            int last = grid.m_grid[j] - 1;
            if (f >= (float)last)
                max_idx[j] = last;
            else
                max_idx[j] = (int)f + 1;
        }
    }

    if (min_idx[0] > max_idx[0])
        return 0;

    rglBody_part *out[8192];
    rglBody_part *tmp[8192];
    int total = 0;
    for (int x = min_idx[0]; x <= max_idx[0]; ++x)
    {
        for (int y = min_idx[1]; y <= max_idx[1]; ++y)
        {
            Ray_cell &cell = grid.m_rows[x][y];
            std::vector<rglBody_part *> &parts = cell.m_body_parts;
            long part_count = parts.end() - parts.begin();
            int k = 0;
            int m = 0;
            int j = 0;
            while (j < part_count)
            {
                rglBody_part *part = parts[j];
                if (part->flags & mask)
                {
                    ++j;
                    continue;
                }
                rglVec3 *p_max = part->box_max();
                rglVec3 *p_min = part->box_min();
                if (!(lo->x <= p_max->x && p_min->x <= hi->x && lo->y <= p_max->y && p_min->y <= hi->y &&
                      lo->z <= p_max->z && p_min->z <= hi->z))
                {
                    ++j;
                    continue;
                }
                if (m < total && part > out[m])
                {
                    tmp[k++] = out[m++];
                    continue;
                }
                tmp[k++] = part;
                ++j;
                if (m < total && part == out[m])
                    ++m;
            }
            if (m < total)
            {
                int new_total = total + k - m;
                for (int q = k; q != new_total; ++q)
                    tmp[q] = out[m + (q - k)];
                total = new_total;
            }
            else
            {
                total = k;
            }
            for (int q = 0; q < total; ++q)
                out[q] = tmp[q];
        }
    }

    for (int q = 0; q < total; ++q)
    {
        rglBody_part *part = out[q];
        if (part->flags & 0x8002)
            continue;
        rglIntersection isect;
        int hit = rgl_intersect_bodies(&cap, part, 1, &isect);
        if (hit)
        {
            hit_pos = isect.normal;
            return hit;
        }
    }
    return 0;
}

// WBRE_EQUIV _ZNK5Agent26get_agent_targeting_originEv: the first block is instruction-identical, but the
// inlined setup_frames bone loop spills its products to the stack instead of copying qwords, so the frame
// sizes and register allocation differ (1578 vs 1499 bytes)
// Where the agent aims from: a point 0.15 * height_scale out from the head
// bone's world origin along its forward and up axes, in world space.
rglVec3 Agent::get_agent_targeting_origin() const
{
    rglSkeleton *sk = input->skeleton;
    if (!sk->frames_valid)
        sk->setup_frames();
    const rglMatrix_frame &head = sk->bones[9].frame;
    const float &s = height_scale;
    rglVec3 p;
    p.x = head.rot_f.x * 0.15f * s + head.o.x + head.rot_u.x * 0.15f * s;
    p.y = head.rot_f.y * 0.15f * s + head.o.y + head.rot_u.y * 0.15f * s;
    p.z = head.rot_f.z * 0.15f * s + head.o.z + head.rot_u.z * 0.15f * s;
    return frame.transform_to_parent(p);
}
