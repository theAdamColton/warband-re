// Reconstructed rglScene and rglEntity: the scene / live-entity container.
// Layouts are pinned to the disassembly: rglEntity carries its owning scene
// pointer (offset 0x8) and its index within the scene (offset 0x10); rglScene
// carries the entity pointer vector at 0xf8 and the entity count at 0x128.

#ifndef WBRE_RGL_SCENE_H
#define WBRE_RGL_SCENE_H

#include <vector>

class rglScene;

struct rglEntity
{
    char pad_[8];      // 0x00 vtable slot
    rglScene *m_scene; // 0x08
    int m_index;       // 0x10
};

class rglScene
{
  public:
    void add_existing_entity(rglEntity *entity);

  private:
    char pad_a_[0xf8];                   // 0x00
    std::vector<rglEntity *> m_entities; // 0xf8
    char pad_b_[0x18];                   // 0x110
    int m_entity_count;                  // 0x128
};

#endif
