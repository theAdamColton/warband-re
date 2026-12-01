// rglEntity: a scene entity and the mesh classes it draws. Only the members
// read by the reconstructed methods are laid out; pads stand in for the rest.

#ifndef WBRE_RGL_ENTITY_H
#define WBRE_RGL_ENTITY_H

#include <cstddef>
#include <vector>

#include "../../include/rgl_math.h"
#include "rgl_scene.h"
#include "rgl_texture.h"

class rglShader
{
  public:
    char pad_0[0xb0];
    int index; // 0x0b0
};

class rglMaterial
{
  public:
    char pad_0[0xac];
    int index;          // 0x0ac
    unsigned int flags; // 0x0b0 bit 16: no sorting; bits 8..10: blend mode; bits 24..27: render order - 8
    char pad_b4[0x168 - 0xb4];
    rglShader *shader;       // 0x168
    rglTexture *textures[5]; // 0x170 (null: unused slot)

    bool has_animated_texture() const
    {
        for (int i = 0; i < 5; i++)
        {
            rglTexture *t = textures[i];
            if (t && t->is_animated())
                return true;
        }
        return false;
    }
};

class rglMesh
{
  public:
    void update_sorting_key();

    char pad_0[0xb0];
    rglMesh *base_mesh; // 0x0b0 shares its vertex/face data when the own flags are clear
    char pad_b8[0x150 - 0xb8];
    rglMaterial *material; // 0x150
    char pad_158[0x164 - 0x158];
    unsigned int color; // 0x164
    char pad_168[0x230 - 0x168];
    bool has_own_vertices; // 0x230
    bool has_own_faces;    // 0x231
    char pad_232[0x2bc - 0x232];
    int face_data_id; // 0x2bc
    char pad_2c0[0x2e4 - 0x2c0];
    int vertex_data_id; // 0x2e4
    char pad_2e8[0x37c - 0x2e8];
    int render_order;               // 0x37c
    unsigned long long sorting_key; // 0x380
    char pad_388[0x3c9 - 0x388];
    bool sorting_key_valid; // 0x3c9

    bool has_animated_texture() const
    {
        if (material)
            return material->has_animated_texture();
        return false;
    }
};

class rglMeta_mesh
{
  public:
    char pad_0[0x48];
    std::vector<rglMesh *> lod_meshes[5]; // 0x48 meshes of each level of detail
    char pad_c0[0xc4 - 0xc0];
    int cur_lod; // 0xc4
};

// Meshes and meta meshes drawn together.
static inline bool has_animated_texture(const std::vector<rglMesh *> &meshes,
                                        const std::vector<rglMeta_mesh *> &meta_meshes)
{
    for (size_t i = 0; i < meshes.size(); i++)
        if (meshes[i]->has_animated_texture())
            return true;
    for (size_t i = 0; i < meta_meshes.size(); i++)
    {
        const std::vector<rglMesh *> &lod = meta_meshes[i]->lod_meshes[meta_meshes[i]->cur_lod];
        for (size_t j = 0; j < lod.size(); j++)
            if (lod[j]->has_animated_texture())
                return true;
    }
    return false;
}

// The extra body of an entity of type 9.
class rglEntity_body
{
  public:
    char pad_0[0x40];
    std::vector<rglMesh *> meshes;           // 0x40
    std::vector<rglMeta_mesh *> meta_meshes; // 0x58
};

class rglEntity
{
  public:
    virtual ~rglEntity();
    virtual int entity_type() const
    {
        return 0;
    }
    virtual const char *entity_type_name() const;
    virtual void start();
    virtual void compute_radius();
    virtual float radius() const;
    virtual void set_radius(const float &r, bool);
    virtual void tick(float dt);
    virtual void pre_tick(const float &dt);
    virtual void set_lod_quality(const float &q)
    {
        lod_quality = q;
    }

    void calculate_current_lod_quality(const rglVec3 &camera);
    bool has_animated_texture() const;

    rglScene *m_scene; // 0x008
    int m_index;       // 0x010 within the scene
    int owner_no;      // 0x014 e.g. the mission object
    int owner_type;    // 0x018 12: mission object
    char pad_1c[0x98 - 0x1c];
    rglVec3 position; // 0x098
    char pad_a8[0x108 - 0xa8];
    std::vector<rglMeta_mesh *> meta_meshes; // 0x108
    std::vector<rglMesh *> meshes;           // 0x120
    char pad_138[0x150 - 0x138];
    void *physics_entity; // 0x150
    char pad_158[0x174 - 0x158];
    float lod_quality; // 0x174
    int flags;         // 0x178 bits 4..7: fixed level of detail + 1 (0: by distance)
    char pad_17c[0x338 - 0x17c];
    rglEntity_body *body; // 0x338 (type 9 only)
};

rglEntity *rglScene::get_entity_with_index(int index) const
{
    for (rglEntity *const *p = &*m_static_entities.begin(); p < &*m_static_entities.end(); p++)
        if ((*p)->m_index == index)
            return *p;
    rglEntity *found = 0;
    for (rglEntity *const *p = &*m_entities.begin(); p < &*m_entities.end(); p++)
        if ((*p)->m_index == index)
            found = *p;
    return found;
}

// Level of detail forced by the editor (-1: none, -2: freeze).
extern int edit_mode_lod_quality;

#endif
