// Agent AI movement: path following, obstacle steering and the combat
// movement / attack decisions of AI-controlled agents.

#define WBRE_NO_RGL_VEC2_NORMALIZE_DEF

#include "../../include/agent.h"
#include "../../include/basic_game.h"
#include "../../include/game.h"
#include "../../include/item.h"
#define WBRE_NO_MISSION_DELETE_OBJECT_DEF
#include "../../include/mission.h"
#include "../../include/rgl_quad.h"
#include "../../include/rgl_random.h"
#include "../../include/rgl_window_manager.h"
#include "../rgl/rgl_ai_mesh.h"
#include "../rgl/rgl_capsule.h"
#include "../rgl/rgl_entity.h"
#include "../rgl/rgl_grid_node.h"
#include "../rgl/rgl_scene.h"
#include "../rgl/rgl_scene_map.h"
#include "../rgl/rgl_terrain_map.h"

#include <math.h>
#include <vector>

#include "../rgl/rgl_gl_common.h"

struct Module_ini_options
{
    char pad_0[0x180];
    int field_180; // 0x180 nonzero: formation members hold position while their group fires
    char pad_184[0x188 - 0x184];
    int field_188; // 0x188
    int field_18c; // 0x18c
};
extern Module_ini_options module_ini_options;

extern unsigned long rgl_cur_msec[5]; // per timer type

// Global pre-target-agent position table.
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

// Result of rgl_intersect_bodies: the surface normal at 0x00 and the contact
// point at 0x10.
class rglIntersection
{
  public:
    rglVec3 normal;           // 0x00
    rglVec3 point;            // 0x10
    char pad_20[0x30 - 0x20]; // 0x20
};

int rgl_intersect_bodies(rglBody_part const *a, rglBody_part const *b, int count, rglIntersection *out);
float get_missile_max_range(const Item &item, const Agent *agent);

// File-static helpers shared with the other agent translation units.
static float human_eye_height(const Agent *agent);
static int weapon_speed_class(int item_id, bool offhand_used);
static void check_musket_detail(Agent *self, Item &item, float dt);
static int get_class_detail(const Agent *agent);
static void process_ai_path_detail(Agent *agent, const bool *flag);

// Agent grid cell coordinate (wrapped by mask) of a world coordinate.
static inline int agent_grid_cell(float v, float cell_size, unsigned int mask)
{
    float f = v / cell_size;
    if (!(f > 0.0f))
        f -= 0.9999999f;
    return (int)f & mask;
}

// Draw/reload progress of the agent's skeleton animation (the struct behind
// input->inner->elems): progress (0..1) at 0x100, duration at 0x18c.
struct Ai_draw_state
{
    char pad_0[0x100];
    float progress; // 0x100
    char pad_104[0x18c - 0x104];
    float duration; // 0x18c
};

extern float rgl_dt[];

static inline float ai_rand01()
{
    return (float)(vc_rand() % 15817) / 15817.0f;
}

// WBRE_WIP _ZN5Agent14do_ai_movementEv: full logic, 23545 vs 22579 B; the target keeps get_entities_near_box, 2x Item::max_ammo and 1 of 2 received_hit out of line (inline budget of the original monolithic agent.cpp; reproduced only with --param large-function-growth=5), and block layout/regalloc still differ
void Agent::do_ai_movement()
{
    if (!ground_quad)
        goto done;

    if (field_8b58 && (field_8b6c & 2) && cur_mission->agents.is_valid(follow_agent_no))
    {
        Agent &f = cur_mission->agents[follow_agent_no];
        float dx = f.position.x - position.x;
        float dy = f.position.y - position.y;
        float dz = f.position.z - position.z;
        float tz = f.position.z - move_target.z;
        float ty = f.position.y - move_target.y;
        float tx = f.position.x - move_target.x;
        float d_self = sqrtf(dx * dx + dy * dy + dz * dz);
        float d_target = sqrtf(tz * tz + tx * tx + ty * ty);
        if (d_target > d_self * 0.1f + 3.0f &&
            move_target_face != cur_mission->agents[follow_agent_no].get_ai_face())
        {
            Agent &g = cur_mission->agents[follow_agent_no];
            move_target = g.position;
            move_target_face = g.get_ai_face();
            field_a78 = 1;
            field_8b58 = 0;
        }
    }
    if (field_8b58)
    {
        rglAI_mesh_face *face = get_ai_face();
        if (face)
        {
            for (int i = 0; i < face->vertex_count; i++)
            {
                rglAI_mesh_vertex *a = face->vertices[i];
                rglAI_mesh_vertex *b = face->vertices[(i + 1) % face->vertex_count];
                if ((b->f_8 - a->f_8) * (position.y - a->f_c) - (b->f_c - a->f_c) * (position.x - a->f_8) <
                    0.0f)
                {
                    if (face == path_faces[0])
                        path_index = 0;
                    else
                    {
                        field_a78 = 1;
                        field_8b58 = 0;
                    }
                    break;
                }
            }
        }
        Agent_path_point &p = path_points[path_index];
        float py = p.pos.y - position.y;
        float px = p.pos.x - position.x;
        float d = sqrtf(py * py + px * px);
        float r = field_a7c >= 1.0f ? field_a7c : 1.0f;
        if (d < r && d + 1.5f < path_points[path_index].pos.z - position.z)
        {
            field_a78 = 1;
            field_8b58 = 0;
        }
    }

    {
        float steer_step = 0.1f;
        float unused_f = 0.0f;
        bool off_quad = false;
        int quad_no = -1;
        float ground_h = 0.0f;
        rglTerrain_map *terrain = cur_mission->scene->m_terrain_map;
        if (terrain)
        {
            terrain->get_height_at(*reinterpret_cast<rglVec2 *>(&position), ground_h, quad_no);
        }
        if (ground_quad && ground_quad->field_8 != quad_no)
            off_quad = true;

        float tx, ty, tz;
        if (field_8b58 && (field_8b6c & 3))
            process_ai_path_detail(this, &off_quad);
        if (field_8b58)
        {
            Agent_path_point &p = path_points[path_index];
            tx = p.pos.x;
            ty = p.pos.y;
            tz = p.pos.z;
        }
        else
        {
            unsigned int mode = field_8b6c;
            tx = position.x;
            ty = position.y;
            tz = position.z;
            if (mode)
            {
                if ((mode & 2) && cur_mission->agents.is_valid(follow_agent_no))
                {
                    rglVec3 v = cur_mission->agents[follow_agent_no].get_current_velocity_vec();
                    Agent &f = cur_mission->agents[follow_agent_no];
                    tz = v.z * 0.8f + f.position.z;
                    ty = v.y * 0.8f + f.position.y;
                    tx = v.x * 0.8f + f.position.x;
                    if (field_8b6c & 0x80)
                    {
                        float side = is_charging() ? 0.25f : 0.4f;
                        float sign = -1.0f;
                        unsigned int k = action_slot[1].state - 275;
                        if (k < 11 && ((0x423UL >> k) & 1))
                            sign = 1.0f;
                        tx = facing.y * side * sign + tx;
                        ty = ty - side * sign * facing.x;
                    }
                    move_target = f.position;
                    move_target_face = f.get_ai_face();
                }
                else if (mode & 1)
                {
                    tx = move_target.x;
                    ty = move_target.y;
                    tz = move_target.z;
                }
            }
            if (field_a78 && move_target_face != get_ai_face())
            {
                if (!compute_path())
                {
                    field_8b58 = 0;
                    field_a78 = 0;
                }
                else
                {
                    field_8b58 = 1;
                    field_a78 = 0;
                    if (!(field_8b6c & 3) || (process_ai_path_detail(this, &off_quad), field_8b58))
                    {
                        Agent_path_point &p = path_points[path_index];
                        tx = p.pos.x;
                        ty = p.pos.y;
                        tz = p.pos.z;
                    }
                }
            }
        }

        float rnd = ai_rand01();
        if (type == 0 && horse_agent_no < 0)
            field_8b98 *= rnd * 0.1f + 0.88f;
        else
            field_8b98 *= rnd * 0.1f + 0.85f;

        rglVec3 dir;
        dir.z = tz - position.z;
        dir.y = ty - position.y;
        dir.x = tx - position.x;
        float dist = dir.normalize();
        if ((integrate_flag & 1) && dist > 0.1f && !off_quad)
        {
            rglCapsule capsule;
            float far_d = 2.0f;
            float near_d = 0.5f;
            if (type == 0 && horse_agent_no == -1)
            {
                far_d = 1.0f;
                near_d = 0.3f;
            }
            if (far_d < dist)
                far_d = dist <= 5.0f ? dist : 5.0f;
            capsule.radius = 0.25f;
            capsule.local_a.x = dir.x * near_d + position.x + 0.0f;
            capsule.local_a.y = dir.y * near_d + position.y + 0.0f;
            capsule.local_a.z = position.z + dir.z * near_d + 1.3f;
            capsule.local_a.w = 0.0f;
            capsule.local_b.x = far_d * dir.x + position.x + 0.0f;
            capsule.local_b.y = far_d * dir.y + position.y + 0.0f;
            capsule.local_b.z = far_d * dir.z + position.z + 1.3f;
            capsule.local_b.w = 0.0f;
            rglVec3 lo = *capsule.box_min();
            rglVec3 hi = *capsule.box_max();

            rglScene *scene = cur_mission->scene;
            rglScene_grid &grid = scene->m_grid;
            int first[2];
            int second[2];
            int const *counts = reinterpret_cast<int const *>(&grid.m_grid_width);
            float const *grid_min = reinterpret_cast<float const *>(&grid.m_min);
            float const *cell_size = reinterpret_cast<float const *>(&grid.m_cell_size);
            for (int axis = 0; axis < 2; ++axis)
            {
                float t = (lo.v[axis] - grid_min[axis]) / cell_size[axis];
                if (t <= 0.0f)
                    first[axis] = 0;
                else
                {
                    int last = counts[axis] - 1;
                    if (t < (float)last)
                        last = (int)t + 1;
                    first[axis] = last;
                }
            }
            for (int axis = 0; axis < 2; ++axis)
            {
                float t = (hi.v[axis] - grid_min[axis]) / cell_size[axis];
                if (t <= 0.0f)
                    second[axis] = 0;
                else
                {
                    int last = counts[axis] - 1;
                    if (t < (float)last)
                        last = (int)t + 1;
                    second[axis] = last;
                }
            }
            rglBody_part *bodies[8192];
            int num_bodies = 0;
            for (int x = first[0]; x <= second[0]; x++)
            {
                for (int y = first[1]; y <= second[1]; y++)
                {
                    rglDimension dim;
                    dim.field_0 = 1;
                    reinterpret_cast<rglGrid_node *>(&grid.m_rows[x][y])
                        ->merge_intersecting_bodies(lo, hi, dim, 2, bodies, num_bodies);
                }
            }
            if (num_bodies > 0)
            {
                rglBody_part *hit = 0;
                float nx = 0.0f;
                float ny = 0.0f;
                bool found = false;
                for (int i = 0; i < num_bodies && !found; i++)
                {
                    rglIntersection isect;
                    if (rgl_intersect_bodies(&capsule, bodies[i], 1, &isect))
                    {
                        hit = bodies[i];
                        nx = isect.normal.x;
                        ny = isect.normal.y;
                        found = true;
                    }
                }
                if (found)
                {
                    if (hit->body_type() == 2)
                    {
                        float limit = ai_face ? 4.0f : 8.0f;
                        if ((hit->box_max()->y - hit->box_min()->y) +
                                (hit->box_max()->x - hit->box_min()->x) <
                            limit)
                        {
                            rglVec3 *bmax = hit->box_max();
                            rglVec3 *bmin = hit->box_min();
                            float cx = (bmin->x + bmax->x) * 0.5f - position.x;
                            float r = ai_rand01();
                            float cy = (bmin->y + bmax->y) * 0.5f - position.y;
                            float s = field_8b98;
                            float k = fabsf(50.0f - (cy * cy + cx * cx));
                            if (dir.x * cy - dir.y * cx <= 0.0f)
                                field_8b98 = (k * 1.5f * 0.02f - s) * (r * 0.5f + 0.5f) + s;
                            else
                                field_8b98 = (r * 0.5f + 0.5f) * (k * -1.5f * 0.02f - s) + s;
                        }
                    }
                    else if (nx * dir.y - ny * dir.x <= 0.0f ||
                             (ai_face && (hit->box_max()->y - hit->box_min()->y) +
                                                 (hit->box_max()->x - hit->box_min()->x) >=
                                             8.0f))
                    {
                        float r = ai_rand01();
                        field_8b98 = (r * 0.5f + 0.5f) * (0.7f - field_8b98) + field_8b98;
                    }
                    else
                    {
                        float r = ai_rand01();
                        field_8b98 = (r * 0.5f + 0.5f) * (-0.7f - field_8b98) + field_8b98;
                    }
                }
            }

            if (horse_agent_no >= 0)
            {
                std::vector<rglEntity *> ents;
                reinterpret_cast<rglScene_map *>(cur_mission->scene)->get_entities_near_box(lo, hi, ents);
                for (std::vector<rglEntity *>::iterator it = ents.begin(); it < ents.end(); ++it)
                {
                    rglEntity *e = *it;
                    if (!e->f_a8 || e->owner_type != 11)
                        continue;
                    int id = e->owner_no;
                    if (id == no || id == horse_agent_no || id == rider_agent_no)
                        continue;
                    Agent &o = cur_mission->agents[id];
                    rglIntersection isect;
                    if (o.type != 1 || !rgl_intersect_bodies(&capsule, (rglBody_part *)e->f_a8, 1, &isect))
                        continue;
                    rglMatrix_frame &mine = input->frame;
                    float ox = o.input->frame.rot_f.x;
                    float oy = o.input->frame.rot_f.y;
                    float oz = o.input->frame.rot_f.z;
                    float d_now = mine.rot_f.x * ox + mine.rot_f.y * oy + mine.rot_f.z * oz;
                    rglMatrix_frame rotated = mine;
                    float step = 0.01f;
                    rotated.rotate_about_up(step);
                    rglMatrix_frame &other = cur_mission->agents[id].input->frame;
                    float d_rot = rotated.rot_f.z * other.rot_f.z + other.rot_f.x * rotated.rot_f.x +
                                  rotated.rot_f.y * other.rot_f.y;
                    field_8b98 += fabsf(d_rot) < fabsf(d_now) ? -0.1f : 0.1f;
                }
            }

            float speed = sqrtf(field_9220.z * field_9220.z + field_9220.y * field_9220.y +
                                field_9220.x * field_9220.x);
            if (speed < 0.3f && (horse_agent_no < 0 ? (type == 0 && (field_8bc8 & 1)) : field_8b94 > 0.9f))
            {
                if (horse_agent_no >= 0 && field_9008 < -0.95f && !(cur_mission->field_d77c & 1) &&
                    cur_mission->scene->m_terrain_map && cur_mission->field_d780 + 5.0f < position.x &&
                    position.x < cur_mission->field_d788 - 5.0f &&
                    cur_mission->field_d784 + 5.0f < position.y &&
                    position.y < cur_mission->field_d78c - 5.0f)
                {
                    int cls = special_class < 0 ? get_class_detail(this) : special_class;
                    unsigned int t = group_no_client;
                    if (!basic_game.mode)
                    {
                        if (t > 7)
                            t = 7;
                    }
                    else if (t > 250)
                        t = 250;
                    if (cur_mission->teams[t].groups[cls].field_8 != 1)
                        ai_state = 3;
                }
                field_9008 -= 0.03f;
            }
            else
                field_9008 += 0.2f;

            if (field_9008 < -1.0f)
                field_9008 = -1.0f;
            else if (field_9008 > 1.0f)
                field_9008 = 1.0f;
            if (field_9008 < -0.1f)
            {
                unsigned long now = rgl_cur_msec[field_9330];
                if ((float)(long)(now - field_9338) / 100000.0f < 0.0f)
                {
                    float r = ai_rand01();
                    if (field_8b98 < 0.0f)
                        field_8b98 -= (r + 0.5f) * (0.3f - field_9008);
                    else
                        field_8b98 += (r + 0.5f) * (0.3f - field_9008);
                    if (ai_rand01() < 0.01f)
                        field_8b98 = -field_8b98;
                }
                else
                {
                    field_8b58 = 0;
                    field_a78 = 1;
                    field_9008 = 1.0f;
                    field_9338 = now + 6000000;
                }
            }
        }

        float steer = field_8b98;
        float speed_scale = 1.0f;
        if (steer < -0.03f || steer > 0.03f)
        {
            dir.rotate_around_z(steer);
            tz = dir.z * dist + position.z;
            ty = dir.y * dist + position.y;
            tx = dir.x * dist + position.x;
        }
        float eye_z = (type == 0 ? human_eye_height(this) : height_scale * 1.5f) + position.z;
        float shoot_speed = get_shoot_speed();
        float aim_z;
        if (!(ai_substate & 1))
        {
            if ((ai_substate & 2) && cur_mission->agents.is_valid(field_b4c))
            {
                Agent &t = cur_mission->agents[field_b4c];
                aim_z = t.position.z;
                float ax = t.position.x;
                float ay = t.position.y;
                aim_z = ((t.type == 0 ? human_eye_height(&t) : t.height_scale * 1.5f) - 0.2f) + aim_z;
                bool lead;
                if (t.horse_agent_no < 0 && t.field_90a0 == 0)
                    lead = (ai_substate & 0x20) != 0;
                else if (ai_substate & 0x20)
                {
                    aim_z -= (float)(field_905c & 1) * 0.8f;
                    lead = true;
                }
                else
                    lead = false;
                if (lead && shoot_speed > 0.1f)
                {
                    float ly = ay - position.y;
                    float lx = ax - position.x;
                    float lz = aim_z - position.z;
                    float d = sqrtf(lz * lz + ly * ly + lx * lx);
                    float r = ai_rand01();
                    float lvl = (float)cur_game->troop_kinds[troop_no].level;
                    float spread = 40.0f - lvl;
                    if (spread < 0.0f)
                        spread = 0.0f;
                    float acc = lvl * 0.02f + 0.6f;
                    if (acc >= 1.0f)
                        acc = 1.0f;
                    float lt = (d / shoot_speed) * acc;
                    float j = (r - 0.5f) * 0.01f * spread + 1.0f;
                    ax += t.field_9220.x * lt * j;
                    ay += t.field_9220.y * lt * j;
                    aim_z += lt * t.field_9220.z * j;
                }
                aim_z -= eye_z;
                aim_dir.x = ax - position.x;
                aim_dir.y = ay - position.y;
                aim_dir.z = aim_z;
            }
            else
            {
                aim_dir.y = ty - position.y;
                aim_dir.x = tx - position.x;
                aim_dir.z = tz - position.z;
                if (sqrtf(aim_dir.z * aim_dir.z + aim_dir.y * aim_dir.y + aim_dir.x * aim_dir.x) < 0.001f)
                    aim_dir = facing;
                aim_z = aim_dir.z;
            }
        }
        else
        {
            aim_z = flee_target.z - eye_z;
            aim_dir.x = flee_target.x - position.x;
            aim_dir.y = flee_target.y - position.y;
            aim_dir.z = aim_z;
        }
        float aim_len = aim_dir.normalize();
        if ((ai_substate & 0x20) && shoot_speed > 0.1f)
        {
            float r = ai_rand01();
            float spread = 0.2f - (float)cur_game->troop_kinds[troop_no].level * 0.005f;
            if (spread <= 0.0f)
                spread = 0.0f;
            float p = (aim_len * 5.1f) / powf(shoot_speed, 1.95f);
            if (aim_z > 0.0f)
                p += aim_z / (shoot_speed * shoot_speed);
            else
                p += aim_z / (shoot_speed * shoot_speed) * 0.2f;
            if (p < 0.0f)
                p = 0.0f;
            else if (p > 1.0f)
                p = 1.0f;
            aim_dir.z = p * ((r - 0.5f) * spread + 1.0f) + aim_dir.z;
            aim_dir.normalize();
        }

        bool enemy_alive = false;
        rglVec3 mv;
        mv.x = tx - position.x;
        mv.y = ty - position.y;
        mv.z = tz - position.z;
        field_8b9c.x = mv.x;
        field_8b9c.y = mv.y;
        if (!cur_mission->field_d7a8 && type == 0 && (ai_substate & 2) && field_904c != 4 &&
            cur_mission->agents.is_valid(field_b4c) && is_enemy(cur_mission->agents[field_b4c]))
            enemy_alive = cur_mission->agents[field_b4c].status == 1;

        float side = 0.0f;
        if (horse_agent_no == -1 && type == 0)
        {
            rglVec2 fwd;
            fwd.x = aim_dir.x;
            fwd.y = aim_dir.y;
            fwd.normalize();
            rglVec2 rel;
            rel.x = mv.x * fwd.y - fwd.x * mv.y;
            rel.y = mv.y * fwd.y + fwd.x * mv.x;
            float r_out;
            if (!field_8b58)
            {
                r_out = field_a7c * 0.9f;
                steer_step = field_a7c * 0.6f;
            }
            else
                r_out = 0.2f;
            float rel_len = rel.normalize();
            rglVec2 in;
            in.x = 0.0f;
            in.y = 0.0f;
            if (rel_len <= ((field_8bc8 & 1) ? steer_step : r_out))
            {
                if (enemy_alive && (field_8b6c & 2) && follow_agent_no == field_b4c && rel_len < steer_step)
                {
                    unsigned long now = rgl_cur_msec[field_b20];
                    float el = (float)(long)(now - field_b28) / 100000.0f;
                    if (el < 3.0f || el > 20.0f)
                    {
                        Mission *m = cur_mission;
                        float cell = m->agent_grid_cell_size;
                        unsigned int mask_x = m->agent_grid_mask_x;
                        unsigned int mask_y = m->agent_grid_mask_y;
                        float py = position.y;
                        float px = position.x;
                        int y0 = agent_grid_cell(py - 1.0f, cell, mask_y);
                        int x0 = agent_grid_cell(px - 1.0f, cell, mask_x);
                        int y1 = agent_grid_cell(py + 1.0f, cell, mask_y);
                        int x1 = agent_grid_cell(px + 1.0f, cell, mask_x);
                        Agent_grid_node ***grid = m->agent_grid;
                        int x = x0;
                        int y = y0;
                        for (;;)
                        {
                            for (Agent_grid_node *n = grid[x][y]; n; n = n->next)
                            {
                                Agent *other = n->agent;
                                if (other == this || other->type != 0 || !is_friend(*other) ||
                                    other->horse_agent_no != -1)
                                    continue;
                                float dy = other->position.y - py;
                                float dx = other->position.x - px;
                                float dz = other->position.z - position.z;
                                if (dz * dz + dy * dy + dx * dx <= 1.0f &&
                                    dy * facing.y + dx * facing.x < -0.2f)
                                    goto blocked;
                            }
                            if (x == x1)
                            {
                                if (y == y1)
                                    break;
                                y = (y + 1) & mask_y;
                                x = x0;
                            }
                            else
                                x = (x + 1) & mask_x;
                        }
                        field_8bfc |= 2;
                        if (el > 20.0f)
                            field_b28 = now;
                    blocked:;
                    }
                }
                field_8bc8 = 0;
            }
            else
            {
                if ((field_8bc8 & 2) ? rel.y > 0.35f : rel.y > 0.45f)
                {
                    field_8bfc |= 1;
                    field_8bc8 |= 2;
                    in.y = 1.0f;
                    field_b28 = rgl_cur_msec[field_b20];
                }
                else if ((field_8bc8 & 4) ? rel.y < -0.35f : rel.y < -0.45f)
                {
                    field_8bc8 |= 4;
                    field_8bfc |= 2;
                    in.y = -1.0f;
                }
                else
                    field_8bc8 &= ~6;
                if ((field_8bc8 & 8) ? rel.x > 0.35f : rel.x > 0.45f)
                {
                    field_8bfc |= 4;
                    field_8bc8 |= 8;
                    in.x = 1.0f;
                }
                else if ((field_8bc8 & 0x10) ? rel.x < -0.35f : rel.x < -0.45f)
                {
                    field_8bc8 |= 0x10;
                    field_8bfc |= 8;
                    in.x = -1.0f;
                }
                else
                    field_8bc8 &= ~0x18;
                field_8bc8 |= 1;
                in.normalize();
                side = rel.x * in.y - rel.y * in.x;
            }
            if (!(field_8b6c & 0x20) || field_9060 <= 2.6f)
                field_8bfc |= 0x100;
        }
        else
        {
            if (field_8b58)
            {
                mv.z = move_target.z - position.z;
                mv.y = move_target.y - position.y;
                mv.x = move_target.x - position.x;
            }
            float d = sqrtf(mv.y * mv.y + mv.x * mv.x + mv.z * mv.z);
            float r_in, r_out;
            if (!field_8b58)
            {
                r_out = field_a7c * 1.2f;
                r_in = field_a7c * 0.8f;
            }
            else
            {
                r_in = 2.0f;
                r_out = 3.0f;
            }
            float spd, lim;
            if (field_8bc8 ? d <= r_in : d <= r_out)
            {
                field_8b94 = 0.0f;
                field_8bc8 = 0;
                spd = 0.0f;
                lim = -0.2f;
            }
            else
            {
                field_8bc8 = 1;
                mv.normalize();
                rglVec2 to;
                to.x = tx - position.x;
                to.y = ty - position.y;
                rglVec2 f;
                f.x = facing.x;
                f.y = facing.y;
                f.normalize();
                to.normalize();
                float ang = atan2f(-(f.y * to.x - to.y * f.x), f.y * to.y + f.x * to.x);
                float s = d * 0.68f;
                field_8b94 = s >= 1.0f ? (s < field_9060 ? s : field_9060) : 1.0f;
                float tv =
                    sqrtf(formation_target.z * formation_target.z + formation_target.y * formation_target.y +
                          formation_target.x * formation_target.x);
                if (field_8b94 < tv &&
                    mv.z * formation_target.z + mv.y * formation_target.y + mv.x * formation_target.x > 0.1f)
                    field_8b94 = tv + field_8b94 * 0.5f;
                float base =
                    horse_agent_no != -1 ? cur_mission->agents[horse_agent_no].field_9258 : field_9258;
                if (ang - base > 0.1f && ang > 0.1f)
                    field_8bfc |= 0x80;
                else if (ang - base < -0.1f && ang < -0.1f)
                    field_8bfc |= 0x40;
                if (field_8bcc ? ang > 0.1f : ang > 0.2f)
                {
                    field_8bcc = 1;
                    float k = 0.9f - ang * 0.6f;
                    field_8b94 *= k >= 0.0f ? k : 0.0f;
                }
                else if (field_8bcc ? ang < -0.1f : ang < -0.2f)
                {
                    field_8bcc = 1;
                    float k = ang * 0.6f + 0.9f;
                    field_8b94 *= k >= 0.0f ? k : 0.0f;
                }
                else
                    field_8bcc = 0;
                if (field_8b94 < 1.2f)
                {
                    field_8b94 = 1.2f;
                    spd = 1.2f;
                    lim = 1.0f;
                }
                else if (field_8b94 > field_9060)
                {
                    field_8b94 = field_9060;
                    spd = field_9060;
                    lim = field_9060 - 0.2f;
                }
                else
                {
                    spd = field_8b94;
                    lim = field_8b94 - 0.2f;
                }
            }
            float ms = cur_mission->agents[type == 0 ? horse_agent_no : no].kick_vel_y;
            if (ms < lim)
                field_8bfc |= 0x10;
            else if (ms > spd + 0.2f && !(field_8b6c & 0x200))
                field_8bfc |= 0x20;
        }

        if (!enemy_alive)
            goto check_block;
        {
            bool shield = false;
            Agent &tgt = cur_mission->agents[field_b4c];
            rglVec2 to2;
            to2.x = tgt.position.x - position.x;
            to2.y = tgt.position.y - position.y;
            float d2 = to2.normalize();
            rglVec3 to3;
            to3.x = tgt.position.x - position.x;
            to3.y = tgt.position.y - position.y;
            to3.z = tgt.position.z - position.z;
            float d3 = to3.normalize();
            Item t_weapon = tgt.get_weapon_item(0);
            int t_horse = tgt.horse_agent_no;
            float t_z = tgt.position.z;
            float my_z = position.z;
            int t_class = tgt.agent_class;
            rglVec3 t_vel = tgt.field_9220;
            float t_x = tgt.position.x;
            float t_y = tgt.position.y;
            rglVec3 t_pv = tgt.pos_vel;
            Item my = get_weapon_item(0);
            Item off = get_weapon_item(1);
            if (off.item_id >= 0)
                shield = off.type() == 7;
            if (my.item_id != -1)
            {
                const Item_kind &ik = item_kinds[my.item_id];
                unsigned char bt = (unsigned char)ik.properties;
                bool bt_xbow = (unsigned)(bt - 16) < 2;
                if ((unsigned)(bt - 8) > 2 && !bt_xbow)
                    goto melee;
                float range = get_missile_max_range(my, this);
                float x = (t_z - my_z) * 0.7f + d2;
                if (x <= 1.0f)
                    x = 1.0f;
                int cls = special_class;
                if (cls < 0)
                    cls = get_class_detail(this);
                long t = group_no_client;
                if (!basic_game.mode)
                {
                    if ((unsigned)group_no_client > 7)
                        t = 7;
                }
                else if ((unsigned)group_no_client > 250)
                    t = 250;
                Group_orders *g = &cur_mission->teams[t].groups[cls];
                for (int f = g->follow_group; f >= 0; f = g->follow_group)
                {
                    long t2 = group_no_client;
                    if (!basic_game.mode)
                    {
                        if ((unsigned)group_no_client > 7)
                            t2 = 7;
                    }
                    else if ((unsigned)group_no_client > 250)
                        t2 = 250;
                    g = &cur_mission->teams[t2].groups[f];
                }
                int st = field_8bd0;
                if (st == 0)
                {
                    if ((bt == 9 || bt_xbow) && my.max_ammo() == (my.cur_ammo & 0xff))
                    {
                        field_8bd0 = 4;
                        field_8bb0 = rgl_cur_msec[field_8ba8];
                        goto end;
                    }
                    if (!(x < range))
                        goto give_up;
                    if (ai_rand01() < (float)cur_game->troop_kinds[troop_no].level * 0.2f + 0.2f)
                    {
                        if (g->fire_order == 0 &&
                            sqrtf(kick_vel_x * kick_vel_x + kick_vel_y * kick_vel_y) >= 0.1f)
                            goto end;
                        int blocker;
                        int r = ai_target_clear(field_b4c, blocker);
                        field_8bd8 = r;
                        if (r == 1)
                        {
                            field_8bd0 = 1;
                            float rr = ai_rand01();
                            float k = (d2 + 70.0f) / 100.0f;
                            if (k < 0.7f)
                                k = 0.7f;
                            else if (k >= 1.2f)
                                k = 1.2f;
                            float w = (k * (rr + 2.5f) * 35.0f) /
                                      (float)(cur_game->troop_kinds[troop_no].level + 35);
                            if (bt == 10)
                                w *= 0.5f;
                            field_8bb0 = rgl_cur_msec[field_8ba8] - (long)(int)(-w * 100000.0f);
                        }
                        else if (r == 0)
                        {
                            int n = select_ranged_target();
                            if (n < 0)
                                goto give_up;
                            field_b4c = n;
                        }
                        else if (r == 3)
                            field_8bd0 = 8;
                        else
                            field_ae4 = 2;
                    }
                    goto end;
                }
                float tv2 = t_vel.z * t_vel.z + t_vel.y * t_vel.y + t_vel.x * t_vel.x;
                if (st == 1)
                {
                    field_8c04 |= 0x1000;
                    bool moving = g->fire_order == 0 &&
                                  !(sqrtf(kick_vel_x * kick_vel_x + kick_vel_y * kick_vel_y) < 0.1f);
                    if (horse_agent_no == -1 && d2 < 2.0f && (t_horse == -1 || tv2 < 2.25f))
                    {
                        ai_state_timer = 0.0f;
                        field_8bd0 = 3;
                        field_8bb0 = rgl_cur_msec[field_8ba8];
                        if ((unsigned)(bt - 8) < 2)
                            field_8bfc &= ~0xf;
                    }
                    else
                    {
                        float el = (float)(long)(rgl_cur_msec[field_8ba8] - field_8bb0) / 100000.0f;
                        if (horse_agent_no == -1 && (unsigned)(bt - 8) < 2 && el > -0.7f)
                            field_8bfc &= ~0xf;
                        if (el > 0.0f)
                        {
                            int blocker;
                            if (ai_target_clear(field_b4c, blocker) != 1)
                                goto reset;
                            field_8bd0 = 3;
                            field_8bb0 = rgl_cur_msec[field_8ba8] + 30000;
                        }
                    }
                    if (moving)
                        goto reset;
                    goto end;
                }
                if (st == 3)
                {
                    if (horse_agent_no == -1)
                    {
                        if (d2 < 2.5f && (t_horse == -1 || tv2 < 1.0f))
                        {
                            ai_state_timer = 0.0f;
                            field_8bd0 = 0;
                        }
                        if ((unsigned)(bt - 8) < 2)
                            field_8bfc &= ~0xf;
                    }
                    if ((float)(long)(rgl_cur_msec[field_8ba8] - field_8bb0) / 100000.0f >= 0.0f)
                        field_8bd0 = 0;
                }
                else if (st == 4)
                {
                    if ((float)(long)(rgl_cur_msec[field_8ba8] - field_8bb0) / 100000.0f < 1.0f)
                        field_8c04 |= 0x1000;
                    if (horse_agent_no == -1 && (t_horse == -1 || tv2 < 2.25f) && input && input->inner)
                    {
                        rglVec2 tv;
                        tv.x = cur_mission->agents[field_b4c].field_9220.x;
                        tv.y = cur_mission->agents[field_b4c].field_9220.y;
                        tv.normalize();
                        float c = -(to2.x * tv.x + to2.y * tv.y);
                        if (c > 0.5f)
                        {
                            Ai_draw_state *ds = (Ai_draw_state *)input->inner->elems;
                            if (((d3 * d3) / (tv2 + 0.01f)) / c - 0.5f < (1.0f - ds->progress) * ds->duration)
                            {
                                ai_state_timer = 0.0f;
                                field_8bd0 = 0;
                                field_ac4 = true;
                            }
                        }
                    }
                    if (horse_agent_no >= 0)
                    {
                        if (ik.properties & (1ull << 52))
                        {
                            field_8bfc &= ~0x10;
                            if (cur_mission->agents[horse_agent_no].kick_vel_y > 0.0f)
                                field_8bfc |= 0x20;
                        }
                    }
                    else if (horse_agent_no == -1)
                    {
                        if ((ik.properties & (1ull << 46)) || (!module_ini_options.field_18c && bt == 9))
                            field_8bfc &= ~0xf;
                    }
                    if (my.max_ammo() != (my.cur_ammo & 0xff))
                        field_8bd0 = 0;
                    if (action_slot[1].state == -1 &&
                        (float)(long)(rgl_cur_msec[field_8ba8] - field_8bb0) / 100000.0f > 1.0f)
                        field_8bd0 = 0;
                }
                else if (st == 7)
                {
                    if (t_weapon.item_id != -1 && shield &&
                        ((unsigned)(t_weapon.type() - 8) < 3 || (unsigned)(t_weapon.type() - 16) < 2))
                    {
                        field_8c04 |= 0x20000;
                        if ((ai_substate & 0x22) == 0x22 && cur_mission->agents.is_valid(field_b4c))
                        {
                            Agent &a = cur_mission->agents[field_b4c];
                            ai_substate &= ~0x20;
                            float ax = a.position.x;
                            float ay = a.position.y;
                            float az = a.position.z;
                            float h = a.type == 0 ? human_eye_height(&a) : a.height_scale * 1.5f;
                            aim_dir.x = ax - position.x;
                            aim_dir.y = ay - position.y;
                            aim_dir.z = ((h - 0.2f) + az) - eye_z;
                        }
                    }
                    if (x < range)
                    {
                        if (ai_rand01() < 0.03f)
                        {
                            int n = select_ranged_target();
                            if (n >= 0)
                            {
                                field_b4c = n;
                                field_8bd0 = 0;
                            }
                        }
                        else
                        {
                            int id = field_b4c;
                            rglBody_part *bl = 0;
                            for (int i = 0; i < num_ai_cache; i++)
                            {
                                if (ai_cache[i].agent_no == id)
                                {
                                    bl = ai_cache[i].blocker;
                                    break;
                                }
                            }
                            if (agent_is_visible(id, bl))
                                goto idle;
                        }
                    }
                    goto end;
                }
                else if (st == 8)
                {
                    Agent &a = cur_mission->agents[field_b4c];
                    rglVec2 v;
                    v.x = a.position.x - position.x;
                    v.y = a.position.y - position.y;
                    v.normalize();
                    if (horse_agent_no != -1 && cur_mission->agents[horse_agent_no].kick_vel_y <= 0.5f)
                    {
                        float fx = input->frame.rot_f.x;
                        float fy = input->frame.rot_f.y;
                        if (v.y * fy + fx * v.x <= 0.0f)
                            field_8bfc |= 0x80;
                        else
                            field_8bfc |= 0x40;
                        if (v.y * fx - fy * v.x <= 0.3f)
                            goto end;
                    }
                    goto idle;
                }
                else
                    goto end;
                if (module_ini_options.field_188 && bt == 9 && x < range)
                    check_musket_detail(this, my, 0.0f);
                goto end;
            }
        melee:
            {
                float r1 = ai_rand01();
                float react = (float)(rgl_config.m_at_0x48 + 1) * 0.15f * (r1 - 0.5f) + 0.9f;
                float fdot = facing.x * to2.x + facing.y * to2.y;
                float k = ai_rand01() * 0.2f + 1.0f;
                float pz = (t_pv.z * k + t_z) - (pos_vel.z * k + position.z);
                float py = (t_pv.y * k + t_y) - (pos_vel.y * k + position.y);
                float px = (t_pv.x * k + t_x) - (k * pos_vel.x + position.x);
                float pd = sqrtf(py * py + px * px + pz * pz);
                float prof = 50.0f;
                const Item_kind *ik;
                if (my.item_id < 0)
                    ik = &item_kinds[0];
                else
                {
                    ik = &item_kinds[my.item_id];
                    if (my.item_id != 0)
                    {
                        Item o = get_weapon_item(1);
                        unsigned int sc = weapon_speed_class(my.item_id, o.item_id >= 0);
                        if (sc < 7)
                            prof = cur_game->troop_kinds[troop_no].f2b8[(int)sc];
                        react *= 100.0f / (float)my.speed_rating();
                    }
                }
                if (field_8bd0 == 3 && agent_class == 1)
                    react *= 0.5f;
                float ty2 = t_pv.y * react + t_y;
                float tx2 = t_pv.x * react + t_x;
                float tz2 = t_pv.z * react + t_z;
                float ey = ty2 - position.y;
                float ex = tx2 - position.x;
                float ez = tz2 - position.z;
                float dpred = sqrtf(ey * ey + ex * ex + ez * ez);
                float mysp =
                    sqrtf(pos_vel.z * pos_vel.z + pos_vel.y * pos_vel.y + pos_vel.x * pos_vel.x) * react;
                float eff;
                float reach;
                if (horse_agent_no < 0)
                    eff = dpred - mysp;
                else
                {
                    float qz = tz2 - (pos_vel.z * react + position.z);
                    float qy = ty2 - (pos_vel.y * react + position.y);
                    float qx = tx2 - (react * pos_vel.x + position.x);
                    if (sqrtf(qz * qz + qy * qy + qx * qx) < dpred - mysp * 0.5f)
                        eff = dpred - mysp;
                    else
                        eff = d2 + 0.2f;
                }
                if (my.item_id == -1)
                    reach = 2.5f;
                else
                    reach = (float)item_kinds[my.item_id].missile_len * 0.01f + 1.1f;
                if (horse_agent_no >= 0)
                    reach -= 0.3f;
                if (t_horse != -1)
                    reach += 0.7f;
                float t_reach = 3.25f;
                if (t_weapon.item_id != -1)
                    t_reach = ((float)item_kinds[t_weapon.item_id].missile_len * 0.01f + 1.9f) * 1.3f;
                Agent &tg = cur_mission->agents[field_b4c];
                int t_90a0 = tg.field_90a0;
                float tface = -to2.y * tg.facing.y - to2.x * tg.facing.x;
                Item t_off = tg.get_weapon_item(1);
                bool t_shield = false;
                if (t_off.item_id >= 0)
                    t_shield = t_off.type() == 7;
                unsigned long long props = ik->properties;
                bool lance = false;
                if ((props & 0x80000000) && fdot > 0.2f && cur_mission->agents.is_valid(horse_agent_no) &&
                    cur_mission->agents[horse_agent_no].action_slot[0].state == 0x22d && pd < 25.0f)
                    lance = couched_lance_ready == 1;
                bool charging = false;
                if (is_charging() && fdot > 0.4f)
                    charging = t_horse != -1 || horse_agent_no >= 0;
                bool engage = shield && t_weapon.item_id != -1;
                int st = field_8bd0;
                if (st > 1)
                {
                    if (st == 2)
                    {
                        field_8c04 |= 0x20000;
                        if ((float)(long)(rgl_cur_msec[field_8bb8] - field_8bc0) / 100000.0f > 0.0f)
                            field_8bd0 = 0;
                        if (t_class == 0 && ai_rand01() < 0.9f)
                        {
                            if (ai_rand01() >= 0.4f)
                                goto idle;
                        retreat:
                            field_8bd0 = 3;
                            field_8bb0 = rgl_cur_msec[field_8ba8] + 20000;
                        }
                        goto end;
                    }
                    if (st == 3)
                    {
                        if (ai_rand01() < 0.02f && horse_agent_no == -1 && !(cur_mission->field_d77c & 1))
                            make_voice(true, 4);
                        if (!(pre_target_agent_position.field_18 & 0x1e00))
                        {
                            int ad = get_attack_dir(0);
                            if (ad == 1)
                                field_8c04 |= 0x400;
                            else if (ad == 0)
                                field_8c04 |= 0x1000;
                            else if (ad == 2)
                                field_8c04 |= 0x200;
                            else if (ad == 3)
                                field_8c04 |= 0x800;
                        }
                        else
                            field_8c04 |= pre_target_agent_position.field_18 & 0x1e00;
                        int ac = agent_class;
                        if (ac != 4 && ac != 7)
                        {
                            float el = (float)(long)(rgl_cur_msec[field_8ba8] - field_8bb0) / 100000.0f;
                            if (el > 0.0f && ac == 1)
                            {
                                if (eff < reach)
                                {
                                    int sr = my.speed_rating();
                                    int lvl = cur_game->troop_kinds[troop_no].level;
                                    field_8bd0 = 4;
                                    field_8bb0 = rgl_cur_msec[field_8ba8] -
                                                 (long)(int)(-(100.0f / (float)sr) *
                                                             (4.9f / (float)(lvl + 40) +
                                                              (float)rgl_config.m_at_0x48 * 0.25f + 0.6f) *
                                                             100000.0f);
                                }
                                else if (el > 8.0f || reach * 4.0f < eff)
                                {
                                    field_8c04 |= 0x20000;
                                    field_8bd0 = 0;
                                }
                            }
                        }
                    }
                    else if (st == 4)
                    {
                        if ((float)(long)(rgl_cur_msec[field_8ba8] - field_8bb0) / 100000.0f > 0.0f ||
                            is_attack_parried_action(action_slot[1].state))
                            field_8bd0 = 0;
                        else if (t_90a0 == 0 || !t_shield || tface <= 0.0f)
                        {
                            if (t_weapon.item_id >= 0 && (unsigned)(t_weapon.type() - 2) < 3 && !t_shield &&
                                tface > 0.0f)
                            {
                                rglVec3 z;
                                z.x = 0.0f;
                                z.y = 0.0f;
                                z.z = 0.0f;
                                float o1, o2;
                                if (cur_mission->check_parry(no, field_b4c, 0, z, z,
                                                             *(const Attack_rec *)&attack_dir, o1, o2) == 0)
                                {
                                    if (prof > 100.0f)
                                        vc_rand();
                                }
                                else if (ai_rand01() < (4.0f - (float)rgl_config.m_at_0x48) * prof * 0.0005f)
                                    field_8bd0 = 0;
                            }
                        }
                        else if (ai_rand01() < 0.03f)
                            field_8bd0 = 0;
                    }
                    else if (st == 7)
                    {
                        field_8c04 |= 0x20000;
                        if ((t_weapon.item_id == -1 || (unsigned)(t_weapon.type() - 2) < 3) && t_class == 0)
                        {
                            float r = ai_rand01();
                            field_8bc0 = rgl_cur_msec[field_8bb8];
                            if (r < 0.4f)
                                goto retreat;
                        }
                        else if ((float)(long)(rgl_cur_msec[field_8bb8] - field_8bc0) / 100000.0f <= 0.0f)
                            goto end;
                        goto idle;
                    }
                    else
                        goto idle;
                    if (!received_hit())
                        goto end;
                    goto idle;
                }
                if ((engage &&
                     (!(props & 0x80000000) || (unsigned)(t_weapon.type() - 8) < 3 ||
                      (unsigned)(t_weapon.type() - 16) < 2) &&
                     !charging && !lance) ||
                    (pd < 2.8f && cur_game->troop_kinds[troop_no].level > 19 &&
                     (shield || my.item_id == -1) && !lance && !charging))
                    field_8c04 |= 0x20000;
                if (!received_hit())
                {
                    if (eff < reach && !charging &&
                        !(ai_rand01() >= prof * 0.004f + 0.5f && horse_agent_no < 0))
                    {
                        field_8bd0 = 3;
                        field_8bb0 = rgl_cur_msec[field_8ba8];
                    }
                    else
                    {
                        unsigned long now;
                        if (engage && !charging && (unsigned)(t_weapon.type() - 2) < 3 &&
                            (now = rgl_cur_msec[field_8bb8],
                             (float)(long)(now - field_8bc0) / 100000.0f > 0.0f))
                        {
                            float p;
                            if (t_class == 1)
                                p = 0.3f - (float)cur_game->troop_kinds[troop_no].level * 0.01f;
                            else if (t_class == 2)
                                p = (float)cur_game->troop_kinds[troop_no].level * 0.05f + 0.5f;
                            else
                                goto counter;
                            if (ai_rand01() < p && tface > 0.0f && eff < t_reach)
                                goto feint;
                        }
                    counter:
                        if (t_weapon.item_id == -1 && my.item_id == -1 &&
                            (now = rgl_cur_msec[field_8bb8],
                             (float)(long)(now - field_8bc0) / 100000.0f > 0.0f) &&
                            tface > 0.0f)
                        {
                            float p;
                            if (t_class == 1)
                                p = (float)cur_game->troop_kinds[troop_no].level * 0.01f;
                            else if (t_class == 2)
                                p = (float)cur_game->troop_kinds[troop_no].level * 0.05f;
                            else
                                goto block;
                            if (ai_rand01() < p + 0.5f && pd < t_reach)
                                goto feint;
                        }
                    block:
                        if (!charging && !shield && (unsigned)((unsigned)props & 0xff) - 2 < 3 &&
                            !(props & 0x4000) &&
                            (now = rgl_cur_msec[field_8bb8],
                             (float)(long)(now - field_8bc0) / 100000.0f > 0.0f) &&
                            t_weapon.item_id != -1 && (unsigned)(t_weapon.type() - 2) < 3 && t_class != 0 &&
                            tface > 0.0f && eff < t_reach && ai_rand01() < prof * 0.01f + 0.1f)
                        {
                            field_8bd0 = 2;
                            field_8bc0 = now - (int)(-(ai_rand01() * 0.5f + 0.6f) * 100000.0f);
                        }
                        else if (d2 < 15.0f && ai_rand01() < 0.005f && horse_agent_no == -1 &&
                                 !(cur_mission->field_d77c & 1) && ai_rand01() >= 0.2f && skin_no != 1)
                            make_voice(true, 4);
                        goto end;
                    feint:
                        field_8bd0 = 7;
                        float r = ai_rand01();
                        field_8bc0 = now - (int)(-(r + r + 1.3f) * 100000.0f);
                    }
                }
                else
                {
                    if (type == 0 && horse_agent_no == -1)
                        field_8bfc = (field_8bfc & ~1) | 2;
                    if (shield)
                    {
                        float r = ai_rand01();
                        field_8bc0 = rgl_cur_msec[field_8bb8] - (long)(int)(-(r + r + 1.3f) * 100000.0f);
                        field_8bd0 = 7;
                    }
                }
                goto end;
            }
        }
    give_up:
        field_8bd0 = 7;
        goto end;
    check_block:
        if ((pre_target_agent_position.field_18 & 0x1e00) && !(pre_target_agent_position.field_18 & 0x3e000))
        {
        reset:
            field_8c04 |= 0x20000;
        }
    idle:
        field_8bd0 = 0;
    end:
        if (module_ini_options.field_180 && field_b40)
        {
            int cls = special_class;
            if (cls < 0)
                cls = get_class_detail(this);
            long t = group_no_client;
            if (!basic_game.mode)
            {
                if ((unsigned)group_no_client > 7)
                    t = 7;
            }
            else if ((unsigned)group_no_client > 250)
                t = 250;
            Group_orders *groups = cur_mission->teams[t].groups;
            rglVec3 fp;
            get_formation_pos(fp);
            unsigned long now;
            if (horse_agent_no == -1 && ground_quad && ground_quad->field_8 == quad_no &&
                formation_rank == 0.0f)
            {
                Group_orders &g = groups[cls];
                if (g.field_4 == 2 ? no == g.field_5c : g.field_4 != 1)
                    goto hold_reset;
                if (field_8bfc & 0xf)
                    goto hold_reset;
                float dy = fp.y - position.y;
                float dx = fp.x - position.x;
                if (dy * dy + dx * dx >= 10.0f || ((unsigned)ai_state > 1 && ai_state != 9))
                    goto hold_reset;
                if (get_weapon_item(0).item_id < 0)
                    goto hold_reset;
                if (!(item_kinds[get_weapon_item(0).item_id].properties & (1ull << 49)))
                {
                    int wt = get_weapon_item(0).type();
                    if ((unsigned)(wt - 16) > 1 && wt != 9)
                        goto hold_reset;
                }
                if (alt_crossbow_stance ||
                    (now = rgl_cur_msec[field_b30], (float)(long)(now - field_b38) / 100000.0f < 0.0f))
                    goto final;
            }
            else
            {
            hold_reset:
                if (!alt_crossbow_stance)
                {
                    field_b38 = rgl_cur_msec[field_b30] + 200000;
                    goto final;
                }
                now = rgl_cur_msec[field_b30];
                if (!((float)(long)(now - field_b38) / 100000.0f >= 0.0f && !(field_8bfc & 0xf)))
                    goto final;
            }
            pre_target_agent_position.field_1c |= 0x20000000;
            field_b38 = now + 200000;
        }
    final:
        {
            rglVec3 md = aim_dir;
            if ((side < -0.001f || side > 0.001f) && (field_8bfc & 0xf) &&
                !((field_8c04 | pre_target_agent_position.field_18) & 0x1e00) && field_8bd0 != 4)
                md.rotate_around_z(-asinf(side));
            md.normalize();
            ai_move_dir = md;
            float h = atan2f(-ai_move_dir.x, ai_move_dir.y);
            float now_s = (float)rgl_cur_msec[2] / 100000.0f;
            float prev_t = field_8bf4;
            field_8bf4 = now_s;
            float w = 0.5f - (now_s - prev_t);
            float prev_h = field_8bdc;
            field_8bdc = h;
            w = w + w;
            if (w < 0.0f)
                w = 0.0f;
            float tr = fabsf(prev_h - h) * rgl_dt[2] + w * field_8bf0;
            if (tr > 1.0f)
                tr = 1.0f;
            field_8bf0 = tr;
        }
    }
done:;
}
