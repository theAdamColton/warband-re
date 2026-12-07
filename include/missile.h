// Reconstructed Missile (part of the rgl framework). The class is polymorphic
// with a vtable at offset 0; `item_id` sits at absolute offset 0x2050 from
// `this` (shared with the non-polymorphic layout used by missile_length).

#ifndef WBRE_MISSILE_H
#define WBRE_MISSILE_H

#include "item.h"     // Item_kind, item_kinds
#include "rgl_math.h" // rglVec3

namespace rgl
{
class Capsule;
}

class rglEntity;
class rglMeta_mesh;

class Missile
{
  public:
    virtual ~Missile() {}
    virtual void _rgl_construct_obj()
    {
        f_1c = 0;
        f_2020 = 0;
        f_205c = 0;
        item_id = -1;
        f_2048 = -1;
        f_206c = 0;
    }
    // Defined out of line in the resource-manager TU (weak, 4990 B): builds the
    // missile's own meta mesh from the item kind's entry.
    rglMeta_mesh *create_missile_meta_mesh() const;
    float missile_length();
    rglVec3 get_movement_dir() const;
    rglVec3 get_velocity_vec() const;
    rglMatrix_frame get_missile_rotation_frame() const;
    void get_trajectory_capsule(class rglCapsule &c, rglVec3 const &dir);
    void stick_make_invisible();
    void update_entity_frame();
    void stick_and_remove_missile();

  private:
    friend class Mission;

    int valid;      // 0x08 slot in use (rglStable_vector)
    int no;         // 0x0c id in cur_mission->missiles
    int pad_10;     // 0x10
    int f_14;       // 0x14
    int f_18;       // 0x18
    char f_1c;      // 0x1c
    char pad_1d[3]; // 0x1d-0x1f
    int f_20;       // 0x20 what the missile stuck into: 1 the
    //                                scene, 2 its own entity's mesh, 3 an agent
    //                                bone, 4 a scene prop, 5 an agent's shield
    int obj_no;                     // 0x24 scene-prop instance (f_20 == 4)
    int agent_no;                   // 0x28 agent instance (f_20 == 3 or 5)
    int bone_no;                    // 0x2c skeleton bone (f_20 == 3)
    rglMatrix_frame frame;          // 0x30 world frame
    char pad_70[0x80 - 0x70];       // 0x70-0x7f
    rglVec3 f_80;                   // 0x80
    float f_90;                     // 0x90
    float f_94;                     // 0x94
    float f_98;                     // 0x98
    char pad_9c[4];                 // 0x9c-0x9f
    rglVec3 f_a0;                   // 0xa0 capsule start point
    rglVec3 f_b0;                   // 0xb0
    char pad_c0[0x20];              // 0xc0-0xdf
    rglVec3 positions[500];         // 0xe0-0x201f
    rglEntity *f_2020;              // 0x2020 the missile's scene entity (0 once removed)
    char pad_2028[4];               // 0x2028-0x202b
    int f_202c;                     // 0x202c
    float f_2030;                   // 0x2030
    char pad_2034[0x2048 - 0x2034]; // 0x2034-0x2047
    int f_2048;                     // 0x2048
    int f_204c;                     // 0x204c
    int item_id;                    // 0x2050
    int f_2054;                     // 0x2054
    int f_2058;                     // 0x2058
    int f_205c;                     // 0x205c
    char pad_2060[12];              // 0x2060-0x206b
    int f_206c;                     // 0x206c
    char pad_tail[0xa0];            // 0x2070-0x210f (sizeof(Missile) = 0x2110)
};

#endif
