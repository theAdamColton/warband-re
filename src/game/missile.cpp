// Missile out-of-line (global) methods. See include/missile.h for the layout.

#include "../../include/missile.h"
#include "../../include/rgl_containers.h"
#include "../../include/mission.h"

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

// The mesh name the item's meta-mesh lookup uses: the first untagged meta mesh
// entry, or the one carrying the item's current modifier, or the kind's name.
static rglString __attribute__((always_inline)) missile_stick_mesh_name(int item, int modifier)
{
    if (item < 0 || item >= num_item_kinds)
        return rglString("Error: Invalid item");
    const Item_kind &k = item_kinds[item];
    unsigned long long mask = 1ULL << (modifier & 0x3f);
    int count = k.modifier_count;
    if (count > 0)
    {
        int best = -1;
        int i = 0;
        do
        {
            unsigned long long flags = k.meta_mesh_entries[i].flags;
            if ((flags & 0xf000000000000000ULL) == 0)
            {
                if (best == -1)
                    best = i;
                if (mask & flags)
                    best = i;
            }
            i++;
        } while (i != count);
        if (best < 0)
            return k.name;
        return k.meta_mesh_entries[best].mesh_name;
    }
    return k.name;
}

// WBRE_EQUIV _ZN7Missile24stick_and_remove_missileEv: identical guard, item lookup, six-way stick switch, offsets, calls and stores; the target lays the switch out as a jump table, keeps two copies of the scene removal and places the item-mesh-name block after the cold paths, while GCC 5.4 uses a compare chain and one shared removal (1827 vs 1899 bytes) - control-flow layout only
void Missile::stick_and_remove_missile()
{
    // The item the stick looks up: the missile's own item, unless the item that
    // fired it is of the bullet type, whose own modifier then applies.
    int item = -1;
    int modifier = 0;
    bool has_item_mesh = false;
    if (!f_1c)
    {
        item = f_2048;
        if (item >= 0)
        {
            if ((unsigned char)item_kinds[item].properties == 10)
                modifier = (unsigned int)f_204c >> 24;
            else
            {
                item = item_id;
                modifier = (unsigned int)f_2054 >> 24;
            }
            has_item_mesh =
                item >= 0 && item < num_item_kinds && item_kinds[item].has_meta_mesh_for_modifier(modifier);
        }
    }

    auto remove_entity = [this]()
    {
        cur_mission->scene->do_remove(f_2020->m_index);
        f_2020 = 0;
    };

    if (!has_item_mesh)
        remove_entity();
    else
        switch (f_20)
        {
        case 1:
            remove_entity();
            break;
        case 2:
        {
            rglEntity *entity = f_2020;
            if (entity && !entity->meshes.empty())
            {
                if (!entity->meshes[0]->m_name.same_as(missile_stick_mesh_name(item, modifier)))
                {
                    if (entity->meshes[0])
                        delete entity->meshes[0];
                    entity->meta_meshes[0] = create_missile_meta_mesh();
                }
            }
            entity->initial_frame = frame;
            break;
        }
        case 3:
        {
            int agent_no = this->agent_no;
            if (agent_no >= 0 && agent_no < cur_mission->agents.num_allocated &&
                cur_mission->agents[agent_no].valid && cur_mission->agents[agent_no].input)
            {
                Agent &agent = cur_mission->agents[agent_no];
                rglMeta_mesh *mesh = create_missile_meta_mesh();
                Agent &agent2 = cur_mission->agents[agent_no];
                rglBone *bone = &agent2.input->skeleton->bones[bone_no];
                mesh->frame = frame;
                bone->meta_meshes.push_back(mesh);
            }
            remove_entity();
            break;
        }
        case 4:
        {
            int obj_no = this->obj_no;
            Mission_object &obj = cur_mission->mission_objects[obj_no];
            if (obj.entity && !(mob_kinds[obj.sub_kind_no].flags_9a & 0x8))
            {
                rglMeta_mesh *mesh = create_missile_meta_mesh();
                rglEntity *entity = obj.entity;
                mesh->frame = frame;
                entity->meta_meshes.push_back(mesh);
                entity->compute_radius();
                cur_mission->stuck_object_nos.push_back(obj_no);
                cur_mission->stuck_meshes.push_back(mesh);
            }
            remove_entity();
            break;
        }
        case 5:
        {
            int agent_no = this->agent_no;
            cur_mission->agents[agent_no].add_missile_to_shield(this, frame);
            remove_entity();
            break;
        }
        default:
            break;
        }

    if (!f_1c)
    {
        if (basic_game.mode == 1)
        {
            // Recycle the missile's own slot in the mission.
            cur_mission->missiles[no].valid = 0;
            cur_mission->missiles.free_ids.push_back(no);
            if (cur_mission->missiles.num - 1 == no)
            {
                cur_mission->missiles.num = 0;
                for (int i = cur_mission->missiles.num_allocated - 1; i >= 0; i--)
                    if (cur_mission->missiles[i].valid)
                    {
                        cur_mission->missiles.num = i + 1;
                        break;
                    }
            }
        }
        else if (f_206c <= 0)
            f_206c = 1;
    }
}
