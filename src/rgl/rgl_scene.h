// Reconstructed rglScene: the scene / live-entity container. The layout is
// pinned to the disassembly: the entity pointer vector at 0xf8 and the entity
// count at 0x128. rglEntity (rgl_entity.h) points back at its scene.

#ifndef WBRE_RGL_SCENE_H
#define WBRE_RGL_SCENE_H

#include <vector>

#include "../../include/rgl_math.h"

class rglEntity;
class rglParticle_system;
class rglRender_context;
class rglLight;
class rglMesh;
struct rglQuad;
class rglBody_part;
class rglAI_mesh_face;

class rglScene
{
  public:
    ~rglScene();
    void add_existing_entity(rglEntity *entity);
    void remove_entity_without_delete(rglEntity *entity);
    void do_remove(unsigned int index);
    // Entity with scene index index: the first static one, else the last dynamic one (null if none).
    inline rglEntity *get_entity_with_index(int index) const;
    // Depth-limited walk over the neighbours of face, keeping the nearest face
    // whose polygon contains pos (at most 1.5 above it).
    void get_neighbour_ai_mesh_face_for_position_aux(const rglVec3 &pos, const rglAI_mesh_face *face,
                                                     const int &max_depth, int depth,
                                                     rglAI_mesh_face *&result, float &distance) const;
    rglAI_mesh_face *get_nearest_ai_mesh_face_for_position(const rglVec3 &pos);
    // The face near pos among the neighbours of face (two levels deep), or null.
    inline rglAI_mesh_face *get_neighbour_ai_mesh_face_for_position(const rglVec3 &pos,
                                                                    rglAI_mesh_face *face);
    void get_ground_height_at(const rglVec3 &pos, float &height, rglQuad *&quad) const;
    // Nonzero when nothing blocks the segment from a to b within max_dist; the blocking body goes to *blocker.
    int check_point_can_see_point(const rglVec3 &a, const rglVec3 &b, float max_dist, rglBody_part **blocker);
    int pre_process_for_textures(const rglVec3 &pos);
    rglEntity *add_entity(int type);
    rglParticle_system *get_empty_burst_particle_system();
    void add_body(rglBody_part *body, const rglMatrix_frame &frame, bool flag);
    void render(rglRender_context *ctx, bool flag);

    std::vector<rglLight *> &lights()
    {
        return m_lights;
    }

    void *mesh_list()
    {
        return &m_at_0x170;
    }

  private:
    rglEntity *create_entity(int type);

  private:
    char pad_a_[0xc0]; // 0x00
    void *m_at_0xc0;   // 0xc0
    char pad_c8[8];    // 0xc8
    void *m_at_0xd0;   // 0xd0
    char pad_d8[8];    // 0xd8

  public:
    std::vector<rglEntity *> m_static_entities; // 0xe0

  private:
    std::vector<rglEntity *> m_entities;         // 0xf8
    std::vector<rglEntity *> m_visible_entities; // 0x110
    int m_entity_count;                          // 0x128
    char pad_12c[0x138 - 0x12c];                 // 0x12c
    int *m_ai_mesh_stamp;                        // 0x138
    std::vector<rglLight *> m_lights;            // 0x140
    std::vector<rglMesh *> m_meshes;             // 0x158
    float m_at_0x170;                            // 0x170
    char pad_174[0x2d0 - 0x174];                 // 0x174

  public:
    rglVec3 bb_min;               // 0x2d0
    rglVec3 bb_max;               // 0x2e0
    rglVec3 bb_size;              // 0x2f0
    rglVec3 bb_center;            // 0x300
    rglVec3 bb_center_parent;     // 0x310
    rglMatrix_frame shadow_frame; // 0x320

  private:
    char pad_360[0x3c0 - 0x360]; // 0x360

  public:
    rglVec3 m_at_0x3c0; // 0x3c0

  private:
    char pad_3d0[0x3d0 - 0x3d0];

  public:
    std::vector<rglParticle_system *> m_particle_systems; // 0x3d0

  private:
    int m_particle_system_count; // 0x3e8
    char pad_3ec[0x3f0 - 0x3ec]; // 0x3ec

  public:
    void remove_finished_particle_systems();
    void clear_particles();
    void clear_entities_lights_particles();

    float
        lod_quality_scale; // 0x3f0 entity LOD quality at distance 1 (quality falls off with distance squared)
    unsigned char m_at_0x3f4; // 0x3f4
};

#endif
