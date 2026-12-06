// Reconstructed rglScene: the scene / live-entity container. The layout is
// pinned to the disassembly: the entity pointer vector at 0xf8 and the entity
// count at 0x128. rglEntity (rgl_entity.h) points back at its scene.

#ifndef WBRE_RGL_SCENE_H
#define WBRE_RGL_SCENE_H

#include <cstddef>
#include <vector>

#include <list>
#include <vector>

#include "../../include/rgl_math.h"
#include "rgl_light.h"
#include "rgl_vec.h"

class rglEntity;
class rglParticle_system;
class rglRender_context;
class rglLight;
class rglMesh;
class rglMaterial;
struct rglQuad;
class rglBody_part;
class rglAI_mesh_face;
class rglTerrain_map;
class rglManifold;
class Game;

class rglShadowmap;

// The spatial grid embedded at 0x00 of the scene. rglScene_map
// (rgl_scene_map.h) has the same layout with the real payload types, but it
// pulls in rgl_entity.h, which needs a complete rglScene, so the scene keeps
// its own pointer-typed copy: only the teardown cares and the generated code
// is identical.
class rglScene_grid
{
  public:
    struct Cell
    {
        std::vector<void *> m_body_parts; // 0x00
        std::list<void *> m_bodies;       // 0x18
        std::vector<void *> m_at_0x30;    // 0x30
        void *m_entities;                 // 0x48
    };

    // One page pool: the page arrays plus the free-list head.
    struct Pool
    {
        std::list<void *> pages; // 0x00
        int page_size;           // 0x18
        void *free;              // 0x20

        void clear()
        {
            for (std::list<void *>::iterator it = pages.begin(); it != pages.end(); ++it)
            {
                delete[] static_cast<char *>(*it);
            }
            pages.clear();
            free = 0;
        }

        ~Pool()
        {
            for (std::list<void *>::iterator it = pages.begin(); it != pages.end(); ++it)
            {
                delete[] static_cast<char *>(*it);
            }
            pages.clear();
        }
    };

    ~rglScene_grid()
    {
        for (int i = 0; i < m_grid_width; ++i)
        {
            delete[] m_rows[i];
        }
        delete[] m_rows;

        m_pool30.clear();
        m_pool58.clear();
        if (m_at_0x80 != 0)
        {
            delete static_cast<char *>(m_at_0x80);
        }
    }

    int m_width;         // 0x00
    int m_height;        // 0x04
    int m_grid_width;    // 0x08 spatial-grid rows
    int m_grid_height;   // 0x0c spatial-grid columns
    rglVec2 m_min;       // 0x10 grid lower bound (x/y)
    rglVec2 m_max;       // 0x18 grid upper bound (x/y)
    rglVec2 m_cell_size; // 0x20 grid cell size (x/y)
    Cell **m_rows;       // 0x28 row array, cell stride 0x50
    Pool m_pool30;       // 0x30
    Pool m_pool58;       // 0x58
    void *m_at_0x80;     // 0x80 head of the 0x80 row vector
    char pad_88[0x10];   // 0x88 tail of that vector (end/end_of_storage)
};

class rglScene
{
    friend class rglShadowmap;
    friend class Agent;
    friend class Game;
    friend class Mission;

  public:
    // The scene tears itself down: everything the clear_all() left behind (the
    // entity/light/mesh/particle vectors) is freed first, then the embedded
    // spatial grid, as the members are destroyed in reverse declaration order.
    // noinline: the windows' deactivate() call it out of line in the target.
    // WBRE_EQUIV _ZN8rglSceneD1Ev: identical teardown (clear_all, the six vector frees, the grid rows/cells and both page pools in reverse declaration order); only the second 0x58-pool walk's `it != head` test is emitted with swapped cmp operands (5 bytes)
    // WBRE_EQUIV _ZN8rglSceneD2Ev: same body as D1, same swapped cmp operands in the second 0x58-pool walk (5 bytes)
    __attribute__((noinline)) inline ~rglScene()
    {
        clear_all();
    }

    void clear_all();
    void add_existing_entity(rglEntity *entity);
    void add_new_tree_entity(int type);
    void remove_entity_without_delete(rglEntity *entity);
    void do_remove(unsigned int index);
    void reset_move_on_entity_pointer(const rglEntity *entity);
    // Entity with scene index index: the first static one, else the last dynamic one (null if none).
    inline rglEntity *get_entity_with_index(int index) const;
    // Depth-limited walk over the neighbours of face, keeping the nearest face
    // whose polygon contains pos (at most 1.5 above it).
    void get_neighbour_ai_mesh_face_for_position_aux(const rglVec3 &pos, const rglAI_mesh_face *face,
                                                     const int &max_depth, int depth,
                                                     rglAI_mesh_face *&result, float &distance) const;
    rglAI_mesh_face *get_nearest_ai_mesh_face_for_position(const rglVec3 &pos);
    rglAI_mesh_face *get_nearest_ai_mesh_face_for_position_using_grid(const rglVec3 &pos) const;
    // The face near pos among the neighbours of face (two levels deep), or null.
    inline rglAI_mesh_face *get_neighbour_ai_mesh_face_for_position(const rglVec3 &pos,
                                                                    rglAI_mesh_face *face);
    void get_ground_height_at(const rglVec3 &pos, float &height, rglQuad *&quad) const;
    // The ground quad part with the most upward-facing normal: a quad whose
    // face normal .y is >= 0.35 is returned at once, composites contribute
    // their quad children, otherwise the largest normal .y below 0.35 wins.
    inline rglBody_part *get_first_quad_part_for_ground();
    // Nonzero when nothing blocks the segment from a to b within max_dist; the blocking body goes to *blocker.
    int check_point_can_see_point(const rglVec3 &a, const rglVec3 &b, float max_dist, rglBody_part **blocker);
    int pre_process_for_textures(const rglVec3 &pos);
    rglEntity *add_entity(int type);
    rglMesh *get_particle_mesh_with_material(rglMaterial *material);
    rglParticle_system *get_empty_burst_particle_system();
    void *add_body(rglBody_part *body, const rglMatrix_frame &frame, bool flag);
    void render(rglRender_context *ctx, bool flag);
    void tick(float dt);
    void render_in_passes(rglRender_context *ctx, int pass, int num_passes);
    // Adds mesh to the scene's shade list, transformed by frame (flag: 1).
    void shade_mesh(rglMesh *mesh, const rglMatrix_frame &frame, int flag);

    // Accumulates the shadow direction and colour of every scene light at pos.
    // WBRE_EQUIV _ZN8rglScene14get_shadow_dirERK7rglVec3RS0_S3_: identical light accumulation; GCC 5.4 assigns the direction/colour temporaries to different SSE registers and schedules the per-component adds differently
    inline void get_shadow_dir(const rglVec3 &pos, rglVec3 &dir, rglVec3 &color)
    {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
        color.x = 0.0f;
        color.y = 0.0f;
        color.z = 0.0f;
        for (size_t i = 0; i < m_lights.size(); i++)
        {
            rglLight *light = m_lights[i];
            float dx, dy, dz;
            float cr, cg, cb;
            if (light->m_type == 2 && (light->m_flags & 1) == 0)
            {
                dx = light->m_direction.x * 0.33f;
                dy = light->m_direction.y * 0.33f;
                dz = light->m_direction.z * 0.33f;
                cr = light->m_color.x;
                cg = light->m_color.y;
                cb = light->m_color.z;
            }
            else
            {
                dx = pos.x - light->m_position.x;
                dy = pos.y - light->m_position.y;
                dz = pos.z - light->m_position.z;
                float len_sq = dx * dx + dy * dy + dz * dz;
                float len = sqrtf(len_sq);
                if (len > 1.0e-10f)
                {
                    float inv = 1.0f / len;
                    dx = dx * inv * 0.33f;
                    dy = dy * inv * 0.33f;
                    dz = dz * inv * 0.33f;
                }
                else
                {
                    dx = 0.0f;
                    dy = 0.33f;
                    dz = 0.0f;
                }
                float inv_sq = 1.0f / (len * len);
                cr = light->m_color.x * inv_sq;
                cg = light->m_color.y * inv_sq;
                cb = light->m_color.z * inv_sq;
            }
            float sum = cg + cr + cb;
            dir.x += dx * sum;
            dir.y += dy * sum;
            dir.z += dz * sum;
            color.x += cr;
            color.y += cg;
            color.z += cb;
        }
        dir.normalize();
        if (color.x > 0.95f)
            color.x = 0.95f;
        if (color.y > 0.95f)
            color.y = 0.95f;
        if (color.z > 0.95f)
            color.z = 0.95f;
    }

    std::vector<rglLight *> &lights()
    {
        return m_lights;
    }

    // Accumulates the lighting of every scene light at pos into light_dir and
    // light_color. flags bit 1 restricts the loop to point lights, bit 2 to the
    // ones without the light's own bit 2, bit 0 skips the visibility check.
    // Point lights contribute inverse-square attenuated colour and a direction
    // weighted by the light's total colour; directional lights use their fixed
    // direction and the given intensity.
    // WBRE_EQUIV _ZN8rglScene21get_lighting_at_pointE7rglVec3S0_RS0_S1_if: fails fuzz --runs 1500 --seed 0x3c6ef372fe94f82a (run #348): written pages differ: target_only=['0xfffff000', '0x100000000'] ; was EQUIV: identical flags gating, delta/normalise, facing test, visibility check and per-light accumulation; the target's rglVec3 by-value arguments arrive split across two SSE registers each (the original 12-byte vector ABI) while this header's rglVec3 is 16 bytes, so only register allocation and spill layout differ
    inline void get_lighting_at_point(rglVec3 pos, rglVec3 dir, rglVec3 &light_dir, rglVec3 &light_color,
                                      int flags, float intensity)
    {
        light_dir.x = 0.0f;
        light_dir.y = 0.0f;
        light_dir.z = 0.0f;
        light_color.x = 0.0f;
        light_color.y = 0.0f;
        light_color.z = 0.0f;
        for (rglLight **it = &*m_lights.begin(); it < &*m_lights.end(); ++it)
        {
            rglLight *light = *it;
            rglVec3 delta;
            float dist;
            float atten;
            if (flags & 2)
            {
                if (light->m_type == 2)
                    continue;
                if (flags & 4)
                    continue;
                delta.x = pos.x - light->m_position.x;
                delta.y = pos.y - light->m_position.y;
                delta.z = pos.z - light->m_position.z;
                dist = delta.normalize();
            }
            else if (light->m_type == 2)
            {
                delta = light->m_direction;
                dist = 1000.0f;
                atten = intensity;
            }
            else if (flags & 4)
                continue;
            else
            {
                delta.x = pos.x - light->m_position.x;
                delta.y = pos.y - light->m_position.y;
                delta.z = pos.z - light->m_position.z;
                dist = delta.normalize();
            }
            float facing = -(dir.y * delta.y) - dir.x * delta.x - dir.z * delta.z;
            if (facing > 0.0f)
            {
                rglVec3 target = light->m_position;
                if (light->m_type == 2)
                {
                    target.x = pos.x - delta.x * dist;
                    target.y = pos.y - delta.y * dist;
                    target.z = pos.z - delta.z * dist;
                }
                else
                {
                    if (!(light->m_range > dist))
                        continue;
                    atten = 1.0f / (dist * dist);
                }
                if ((flags & 1) == 0)
                {
                    rglVec3 eye;
                    eye.x = pos.x - delta.x * 0.05f;
                    eye.y = pos.y - delta.y * 0.05f;
                    eye.z = pos.z - delta.z * 0.05f;
                    if (check_point_can_see_point(eye, target, 150.0f, 0) == 0)
                        continue;
                }
                if (light->m_flags & 1)
                    atten *= 0.5f;
                float facing_term = facing * 0.9f + 0.1f;
                float w = facing_term * atten;
                float sum = light->m_color.x + light->m_color.y + light->m_color.z;
                light_color.x += w * light->m_color.x;
                light_color.y += w * light->m_color.y;
                light_color.z += w * light->m_color.z;
                light_dir.x += sum * ((facing_term * (atten * delta.x)) * 0.33f);
                light_dir.y += (((delta.y * atten) * facing_term) * 0.33f) * sum;
                light_dir.z += (((delta.z * atten) * facing_term) * 0.33f) * sum;
            }
        }
        light_dir.normalize();
    }

    // Appends a default-initialised light (direction (0, 1, 0), attenuation (0, 1, 0))
    // to the scene's light list and returns it.
    // WBRE_EQUIV _ZN8rglScene9add_lightEv: identical new/init/push_back/return; the target inlines _M_emplace_back_aux's cold path (calling _M_check_len/_M_allocate directly, light kept in rbx, no frame) while GCC 5.4 calls the out-of-line weak _M_emplace_back_aux with the light spilled to a canaried frame
    inline rglLight *add_light()
    {
        rglLight *light = new rglLight;
        light->m_type = 0;
        light->m_color.x = 0;
        light->m_color.y = 0;
        light->m_color.z = 0;
        light->m_base_color.x = 0;
        light->m_base_color.y = 0;
        light->m_base_color.z = 0;
        light->m_position.x = 0;
        light->m_position.y = 0;
        light->m_position.z = 0;
        light->m_delta.x = 0;
        light->m_delta.y = 0;
        light->m_delta.z = 0;
        light->m_direction.x = 0;
        light->m_direction.y = 1.0f;
        light->m_direction.z = 0;
        light->m_range = 0;
        light->m_atten0 = 0;
        light->m_atten1 = 1.0f;
        light->m_atten2 = 0;
        light->m_theta = 0;
        light->m_phi = 0;
        light->m_flags = 0;
        light->m_flicker_magnitude = 0;
        light->m_f_74 = 0;
        light->m_flicker_interval = -1;
        m_lights.push_back(light);
        return light;
    }

    void *mesh_list()
    {
        return &m_at_0x170;
    }

  private:
    rglEntity *create_entity(int type);

  private:
    rglScene_grid m_grid; // 0x00 embedded spatial grid (destroyed last)
    static_assert(sizeof(rglScene_grid) == 0x98, "rglScene_grid layout");

  public:
    rglTerrain_map *m_terrain_map; // 0x98 terrain grid the AI mesh is built from

  private:
    unsigned long long m_at_0xa0; // 0xa0 two rglVec2 pairs handed to the render context
    unsigned long long m_at_0xa8; // 0xa8
    unsigned long long m_at_0xb0; // 0xb0
    unsigned long long m_at_0xb8; // 0xb8
    void *m_at_0xc0;              // 0xc0
    char pad_c8[8];               // 0xc8
    void *m_at_0xd0;              // 0xd0
    int m_at_0xd8;                // 0xd8 cleared by render_in_passes
    char pad_dc[4];               // 0xdc

  public:
    std::vector<rglEntity *> m_static_entities; // 0xe0

  private:
    std::vector<rglEntity *> m_entities;         // 0xf8
    std::vector<rglEntity *> m_visible_entities; // 0x110
    int m_entity_count;                          // 0x128
    char pad_12c[4];                             // 0x12c
    rglManifold *m_manifold;                     // 0x130 path-finding/collision manifold
    int *m_ai_mesh_stamp;                        // 0x138
    std::vector<rglLight *> m_lights;            // 0x140
    std::vector<rglMesh *> m_meshes;             // 0x158
    float m_at_0x170;                            // 0x170
    char pad_174[0x19c - 0x174];                 // 0x174
    unsigned char m_at_0x19c;                    // 0x19c
    char pad_19d[0x1a0 - 0x19d];                 // 0x19d
    unsigned long long m_at_0x1a0;               // 0x1a0

  public:
    unsigned char m_shadow_ortho; // 0x1a8 skip shadow projection normalisation
    char pad_1a9[0x270 - 0x1a9];  // 0x1a9
    rglVec3 m_shadow_s;           // 0x270 shadow projection row (u)
    rglVec3 m_shadow_t;           // 0x280 shadow projection row (v)
    rglVec3 m_shadow_b;           // 0x290 shadow projection row (w)
    rglVec3 m_shadow_o;           // 0x2a0 shadow projection origin
    float m_shadow_u0;            // 0x2b0 u range
    float m_shadow_u1;            // 0x2b4
    float m_shadow_v0;            // 0x2b8 v range
    float m_shadow_v1;            // 0x2bc
    float m_shadow_w0;            // 0x2c0 w range
    float m_shadow_w1;            // 0x2c4
    char pad_2c8[0x2d0 - 0x2c8];  // 0x2c8

  public:
    rglVec3 bb_min;               // 0x2d0
    rglVec3 bb_max;               // 0x2e0
    rglVec3 bb_size;              // 0x2f0
    rglVec3 bb_center;            // 0x300
    rglVec3 bb_center_parent;     // 0x310
    rglMatrix_frame shadow_frame; // 0x320

  private:
    char pad_360[0x3a0 - 0x360]; // 0x360
    rglVec3 m_at_0x3a0;          // 0x3a0

  public:
    rglVec3 m_at_0x3b0; // 0x3b0 camera direction
    rglVec3 m_at_0x3c0; // 0x3c0 camera position

  private:
    char pad_3d0[0x3d0 - 0x3d0];

  public:
    std::vector<rglParticle_system *> m_particle_systems; // 0x3d0

  private:
    int m_particle_system_count; // 0x3e8
    int m_f_0x3ec;               // 0x3ec copied into each new particle system's 0x1cc

  public:
    void remove_finished_particle_systems();
    void clear_particles();
    void clear_entities_lights_particles();

    float
        lod_quality_scale; // 0x3f0 entity LOD quality at distance 1 (quality falls off with distance squared)
    unsigned char m_at_0x3f4; // 0x3f4
};

#endif
