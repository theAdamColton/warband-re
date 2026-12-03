// Reconstructed rglScene: the scene / live-entity container. The layout is
// pinned to the disassembly: the entity pointer vector at 0xf8 and the entity
// count at 0x128. rglEntity (rgl_entity.h) points back at its scene.

#ifndef WBRE_RGL_SCENE_H
#define WBRE_RGL_SCENE_H

#include <vector>

class rglEntity;
class rglParticle_system;
struct rglVec3;
struct rglQuad;
class rglBody_part;

class rglScene
{
  public:
    ~rglScene();
    void add_existing_entity(rglEntity *entity);
    void remove_entity_without_delete(rglEntity *entity);
    void do_remove(unsigned int index);
    // Entity with scene index index: the first static one, else the last dynamic one (null if none).
    inline rglEntity *get_entity_with_index(int index) const;
    void get_ground_height_at(const rglVec3 &pos, float &height, rglQuad *&quad) const;
    // Nonzero when nothing blocks the segment from a to b within max_dist; the blocking body goes to *blocker.
    int check_point_can_see_point(const rglVec3 &a, const rglVec3 &b, float max_dist, rglBody_part **blocker);

  private:
    char pad_a_[0xe0]; // 0x00

  public:
    std::vector<rglEntity *> m_static_entities; // 0xe0

  private:
    std::vector<rglEntity *> m_entities; // 0xf8
    char pad_b_[0x18];                   // 0x110
    int m_entity_count;                  // 0x128
    char pad_12c[0x3d0 - 0x12c];         // 0x12c

  public:
    std::vector<rglParticle_system *> m_particle_systems; // 0x3d0

  private:
    int m_particle_system_count; // 0x3e8
    char pad_3ec[0x3f0 - 0x3ec]; // 0x3ec

  public:
    void remove_finished_particle_systems();
    void clear_particles();

    float
        lod_quality_scale; // 0x3f0 entity LOD quality at distance 1 (quality falls off with distance squared)
};

#endif
