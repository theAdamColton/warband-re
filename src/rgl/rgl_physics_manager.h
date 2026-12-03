// rglPhysicsManager: manages physics entities and collision detection.

#ifndef WBRE_RGL_PHYSICS_MANAGER_H
#define WBRE_RGL_PHYSICS_MANAGER_H

#include <cstddef>

#include "../../include/rgl_math.h"

class rglBody_part;
class hkpCharacterProxy;

class rglPhysicsManager
{
    char pad_0[0x30];

  public:
    void *f_30; // 0x30

    void create_tree_collision();
    void create_tree_collision_end();
    void *find_entity_with_data(const rglBody_part *body_part);
    void set_entity_filter_with_body_flags(void *entity, int flags);
    void set_character_position(hkpCharacterProxy *proxy, rglVec3 pos, bool b);

  private:
    char pad_38[0x60 - 0x38];
    void *f_60; // 0x60
    void *f_68; // 0x68
    char pad_70[0x78 - 0x70];
    void **m_begin; // 0x78
    void **m_end;   // 0x80
    char pad_88[0x90 - 0x88];
};

extern rglPhysicsManager rgl_physics_manager;

#endif
