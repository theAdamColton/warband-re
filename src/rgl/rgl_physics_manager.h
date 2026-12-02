// rglPhysicsManager: manages physics entities and collision detection.

#ifndef WBRE_RGL_PHYSICS_MANAGER_H
#define WBRE_RGL_PHYSICS_MANAGER_H

#include <cstddef>

class rglBody_part;

class rglPhysicsManager
{
  public:
    void create_tree_collision();
    void create_tree_collision_end();
    void *find_entity_with_data(const rglBody_part *body_part);

  private:
    char pad_0[0x60];
    void *f_60; // 0x60
    void *f_68; // 0x68
    char pad_70[0x78 - 0x70];
    void **m_begin; // 0x78
    void **m_end;   // 0x80
    char pad_88[0x90 - 0x88];
};

#endif
