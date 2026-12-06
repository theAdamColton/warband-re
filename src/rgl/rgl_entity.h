// rglEntity: a scene entity and the mesh classes it draws. Only the members
// read by the reconstructed methods are laid out; pads stand in for the rest.

#ifndef WBRE_RGL_ENTITY_H
#define WBRE_RGL_ENTITY_H

#include <cmath>
#include <cstddef>
#include <cstring>
#include <vector>

#include "../../include/rgl_containers.h"
#include "../../include/rgl_math.h"
#include "rgl_body_part.h"
#include "rgl_physics_manager.h"
#include "rgl_resource.h"
#include "rgl_scene.h"
#include "rgl_string.h"
#include "rgl_texture.h"
#include "rgl_vec.h"

// The physics side of an entity: the Havok world object stored at rglEntity
// 0x150. Only its setShape vtable slot (0x28) is reached by
// change_frame_and_scale; the earlier slots are padding so setShape lands at
// the real object's offset. Never instantiated, so no vtable is emitted.
class rgl_entity_physics_proxy
{
  public:
    virtual void proxy_vf0() = 0;
    virtual void proxy_vf1() = 0;
    virtual void proxy_vf2() = 0;
    virtual void proxy_vf3() = 0;
    virtual void proxy_vf4() = 0;
    virtual void set_shape(void *shape) = 0;
};
class rglIO_Stream;
class rglParticle_system;
class rglRender_context;
// What the scene renderer hands to rglEntity::render: the entity was picked
// out by the scene's own visibility test (byte 0), the rest is filled in by
// the caller.
struct rglRender_prerequisites
{
    bool m_picked;
};

// One corner (vertex instance) of a mesh face: 72 bytes.
struct rglCorner
{
    rglTrueVec3 v0;    // 0x00
    char pad_0c[0x18]; // 0x0c
    rglTrueVec3 v1;    // 0x24
    rglVec2 uv;        // 0x30
    short s;           // 0x38
    unsigned int u0;   // 0x3c
    unsigned int u2;   // 0x40
    unsigned int u1;   // 0x44
}; // 0x48

// One corner's skinning: the four bone weights and the bone each came from.
struct rglCorner_skin_data
{
    float weight[4];       // 0x00
    unsigned char bone[4]; // 0x10
}; // 20

struct rglMesh_vertex
{
    rglTrueVec3 a; // 0x00 position
    rglTrueVec3 b; // 0x0c position, duplicated by add_vertex
}; // 24

struct rglVertex_group
{
    ~rglVertex_group()
    {
        if (ptr)
            delete ptr;
    }
    int m_group;    // 0x00 the bone (vertex-group) index
    char pad_4[4];  // 0x04
    char *ptr;      // 0x08 first (vertex, weight) pair of the group
    char *f_10;     // 0x10 one past the last pair
    char pad_18[8]; // 0x18
}; // 32

struct rglMesh_face
{
    unsigned short a; // 0x00
    unsigned short b; // 0x02
    unsigned short c; // 0x04
}; // 6

struct rglShader_stage
{
    void read(rglIO_Stream &stream);

    int f_0;
    unsigned int f_4;
    unsigned int f_8;
    unsigned int f_c;
    char pad_10[4];
};

class rglShader : public rglResource
{
  public:
    inline ~rglShader() {}
    virtual int resource_type()
    {
        return 4;
    }
    virtual void read(rglIO_Stream &);
    virtual void write(rglIO_Stream &);

    unsigned int f_ac;
    int index; // 0x0b0
    unsigned int f_b4;
    int f_b8;                     // 0x0b8 count of m_uniform_names (max 3)
    rglString m_uniform_names[3]; // 0x0c0
    rglString f_288;              // 0x288
    rglShader_stage m_stages[4];  // 0x320
    int f_370;                    // 0x370 count of m_stages (max 4)
    void *m_technique;            // 0x378 matching HLSL technique (lazy in create_hlsl_techniques)
};

class rglMaterial : public rglResource
{
  public:
    virtual ~rglMaterial() {}
    virtual int resource_type()
    {
        return 3;
    }

    virtual void read(rglIO_Stream &stream);
    virtual void write(rglIO_Stream &stream);

    rglMaterial()
    {
        index = 0;
        flags = 0;
        f_198 = -1;
        f_19c = -1;
        f_1a0 = 0;
        textures[0] = 0;
        textures[1] = 0;
        textures[2] = 0;
        textures[3] = 0;
        textures[4] = 0;
        shader = 0;
        f_1a8 = 0;
        f_150 = 0.0f;
        f_154 = 0.0f;
        f_158 = 0.0f;
        f_160 = 1.0f;
    }

    int index;          // 0x0ac
    unsigned int flags; // 0x0b0 bit 16: no sorting; bits 8..10: blend mode; bits 24..27: render order - 8
    char pad_b4[0xb8 - 0xb4];
    rglString m_at_0xb8;     // 0xb8
    float f_150;             // 0x150
    float f_154;             // 0x154
    float f_158;             // 0x158
    char pad_15c[4];         // 0x15c
    float f_160;             // 0x160
    char pad_164[4];         // 0x164
    rglShader *shader;       // 0x168
    rglTexture *textures[5]; // 0x170 (null: unused slot)
    int f_198;               // 0x198 (-1 in ctor)
    int f_19c;               // 0x19c (-1 in ctor)
    int f_1a0;               // 0x1a0
    void *f_1a8;             // 0x1a8 (total size 0x1b0)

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

// Three vectors and a radius (a bounding volume), zeroed on construction.
struct rglMesh_bounds
{
    rglMesh_bounds()
    {
        r = 0;
        a.x = 0;
        a.y = 0;
        a.z = 0;
        b.x = 0;
        b.y = 0;
        b.z = 0;
        c.x = 0;
        c.y = 0;
        c.z = 0;
    }
    rglVec3 a; // 0x00
    rglVec3 b; // 0x10
    rglVec3 c; // 0x20
    float r;   // 0x30
};

// The mesh's deform buffer: a handle, the data and its count.
struct rglMesh_deform_data
{
    rglMesh_deform_data()
    {
        count = 0;
        handle = 0;
        data = 0;
    }
    void *handle; // 0x00
    int *data;    // 0x08
    int count;    // 0x10
};

class rglLight;

class rglMesh : public rglResource
{
  public:
    struct rglRender_rec_copy_data
    {
        char pad_0[8];         // 0x00
        rglMaterial *material; // 0x08
        int at_0x10;           // 0x10
        int type;              // 0x14
        int at_0x18;           // 0x18
        unsigned int color;    // 0x1c
        char pad_20[0x58 - 0x20];
        rglMatrix_frame frame; // 0x58
        char pad_98[8];        // 0x98
    };

    virtual ~rglMesh();
    virtual int resource_type()
    {
        return 1;
    }
    virtual void update_sorting_key();

    void set_base_mesh(rglMesh *m);
    void set_material(rglMaterial *m);
    void check_deform_to_time();
    void tick_particle_systems(rglEntity *entity, float const &dt, rglMatrix_frame const &frame);
    void ensure_local();
    void set_mesh_render_state() const;
    int get_unique_allocated_size();
    int render(rglRender_context *ctx, rglMatrix_frame const &frame);
    void rescale_mesh_2d(const rglVec2 &a, const rglVec2 &b);
    void compute_bounding_box(rglVec3 &min, rglVec3 &max, bool flag) const;
    void recompute_bounding_box();
    void rescale_mesh_2d_repeat_x(const rglVec2 &a, const rglVec2 &b, const float &scale, const int &flag);
    void rescale_mesh_2d_repeat_y(const rglVec2 &a, const rglVec2 &b, const float &scale, const int &flag);
    // Both defined inline in their own headers (rgl_mesh_ctor.h,
    // rgl_mesh_copy.h): the original calls the constructor everywhere,
    // create_copy included, so the copy's header never sees its body.
    rglMesh();
    rglMesh *create_copy();
    rglMesh *create_reference_copy();
    int add_vertex(const rglTrueVec3 &v);
    void add_face(int a, int b, int c);
    void scale_vertices(const rglVec3 &scale, bool axis, float factor);
    void scale_vertices(float factor);
    void translate_vertices(const rglTrueVec3 &v);

    int add_face_corner(int face_id, const rglVec2 &uv, const unsigned int &mat, const rglTrueVec3 &v,
                        const unsigned int &flag);
    void add_line(const rglVec3 &a, const rglVec3 &b, const unsigned int &color, const float &scale);
    void add_pixel_line(const int &orientation, const rglVec2 &pos, const float &offset, const float &start,
                        const float &end, const unsigned int &color);
    int add_triangle_corner(int vertex, const rglVec2 &uv, const unsigned int &color);
    void add_triangle(const rglTrueVec3 &a, const rglTrueVec3 &b, const rglTrueVec3 &c, const rglVec2 &uv0,
                      const rglVec2 &uv1, const rglVec2 &uv2, const unsigned int &color);

    void generate_skin_data();
    void clear();
    void clear_with_swap();
    int remove_unused_vertex_data();
    void add_rect(const rglVec3 &a, const rglVec3 &b, const rglVec2 &uv0, const rglVec2 &uv1,
                  const unsigned int &color);
    void add_rectangle(const rglVec3 &base, const rglVec2 &size, const rglVec2 &uv0, const rglVec2 &uv1,
                       const unsigned int &color);
    void compute_corner_normals();
    void add_mesh_aux(rglMesh const *mesh, rglMatrix_frame const &frame, int a, unsigned int b, bool c);

    char pad_ac[0xb0 - 0xac];
    rglMesh *base_mesh;                  // 0x0b0 shares its vertex/face data when the own flags are clear
    rglString m_b8;                      // 0x0b8
    rglMaterial *material;               // 0x150
    int f_158;                           // 0x158
    int f_15c;                           // 0x15c
    bool f_160;                          // 0x160
    unsigned int color;                  // 0x164
    int f_168;                           // 0x168
    int f_16c;                           // 0x16c
    int f_170;                           // 0x170
    char f_174;                          // 0x174
    rglMatrix_frame f_178;               // 0x178
    std::vector<rglCorner> face_corners; // 0x1b8
    std::vector<rglCorner_skin_data> corner_skin; // 0x1d0
    std::vector<rglMesh_vertex> mesh_vertices;    // 0x1e8
    std::vector<rglVertex_group> vertex_groups;   // 0x200
    std::vector<rglMesh_face> deform_weights;     // 0x218
    bool has_own_vertices;                        // 0x230
    bool has_own_faces;                           // 0x231
    int f_234;                                    // 0x234
    std::vector<rglParticle_system *> v_238;      // 0x238
    rglLight *f_250;                              // 0x250 light attached to the mesh
    float deform_time_a;                          // 0x258
    float deform_time_b;                          // 0x25c
    rglMesh_deform_data deform;                   // 0x260
    rglMatrix_frame f_278;                        // 0x278
    int render_flags;                             // 0x2b8
    int face_data_id;                             // 0x2bc
    int f_2c0;                                    // 0x2c0
    int f_2c4;                                    // 0x2c4
    int f_2c8;                                    // 0x2c8
    bool f_2cc;                                   // 0x2cc
    int f_2d0;                                    // 0x2d0
    int f_2d4;                                    // 0x2d4
    int f_2d8;                                    // 0x2d8
    int f_2dc;                                    // 0x2dc
    int f_2e0;                                    // 0x2e0
    int vertex_data_id;                           // 0x2e4
    int f_2e8;                                    // 0x2e8
    bool f_2ec;                                   // 0x2ec
    int f_2f0;                                    // 0x2f0
    int f_2f4;                                    // 0x2f4
    int f_2f8;                                    // 0x2f8
    rglMatrix_frame f_2fc;                        // 0x2fc
    rglMatrix_frame f_33c;                        // 0x33c
    int render_order;                             // 0x37c
    unsigned long long sorting_key;               // 0x380
    void *f_388;                                  // 0x388
    int f_390;                                    // 0x390
    rglMesh_bounds f_394;                         // 0x394
    bool is_shared;         // 0x3c8 owned elsewhere: meta meshes don't delete it on clear
    bool sorting_key_valid; // 0x3c9

    bool has_animated_texture() const
    {
        if (material)
            return material->has_animated_texture();
        return false;
    }
};

static inline int rgl_face_data_id(unsigned int flags)
{
    if (!(flags & 0x20000000))
        return 0;
    if ((int)flags < 0)
        return (flags & 0x40000000) ? 3 : 2;
    return (flags >> 30) & 1;
}

// WBRE_EQUIV _ZN7rglMesh12set_materialEP11rglMaterial: fails gate --seed 0xee8787d75b21d48d (run #12): return (i32) differs: target=0x1000000 vs ours=0x0; was EQUIV: same refcount, material and face-data-id update; GCC hoists the face-id computation blocks out of line, keeps the old top-bit value in ecx and re-derives the new one in the signed branch instead of caching it (291 vs 342 bytes)
__attribute__((noinline)) inline void rglMesh::set_material(rglMaterial *m)
{
    if (material == m)
        return;

    if (material)
    {
        material->f_1a0--;
        if (!m)
        {
            material = 0;
            sorting_key_valid = false;
            return;
        }

        int old_face_data = rgl_face_data_id(material->shader->f_ac);
        int new_face_data = rgl_face_data_id(m->shader->f_ac);
        if (old_face_data != new_face_data)
        {
            face_data_id = new_face_data;
            f_2cc = true;
        }
    }

    material = m;
    sorting_key_valid = false;
    if (m)
        m->f_1a0++;
}

// One (vertex, weight) pair of a vertex group: 8 bytes.
struct rglVertex_skin_pair
{
    int vertex;   // 0x00 mesh vertex index
    float weight; // 0x04
}; // 8

// Builds the mesh's per-corner skin data.
// WBRE_EQUIV _ZN7rglMesh18generate_skin_dataEv: identical algorithm, field offsets, call sequence (five operator new[], five memset, search_string("_fem"), the vertex-group weight pass, corner_skin.resize, the per-corner normalise, five operator delete[]) and edge cases; only codegen differs -- the target narrows the mesh-vertex count to 32 bits before the /24 (ours keeps the 64-bit reciprocal and truncates), keeps the four bone arrays in r13/r14/rbp while we reload them from the stack, and lays the weight pass out as a rotated loop where the target's runs inline (1017 vs 1049 bytes) For every vertex the four strongest
// bones of the "_fem" deformation set are remembered (at most four per corner),
// then each corner is normalised so its four weights add up to one.
inline void rglMesh::generate_skin_data()
{
    unsigned int vertex_count = (unsigned int)mesh_vertices.size();
    float *weights = new float[(size_t)vertex_count * 4];
    int *bone_0 = new int[vertex_count];
    int *bone_1 = new int[vertex_count];
    int *bone_2 = new int[vertex_count];
    int *bone_3 = new int[vertex_count];
    memset(weights, 0, (size_t)vertex_count * 4 * sizeof(float));
    memset(bone_0, 0, vertex_count * sizeof(int));
    memset(bone_1, 0, vertex_count * sizeof(int));
    memset(bone_2, 0, vertex_count * sizeof(int));
    memset(bone_3, 0, vertex_count * sizeof(int));
    int *slot_bones[4] = {bone_0, bone_1, bone_2, bone_3};

    bool fem = m_name.search_string(rglString("_fem"), 0) >= 0;
    if (fem && f_390 > 20)
        f_390 = 20;

    for (size_t i = 0; i < vertex_groups.size(); i++)
    {
        rglVertex_group &group = vertex_groups[i];
        if (fem && group.m_group > 19)
            continue;

        rglVertex_skin_pair *begin = (rglVertex_skin_pair *)group.ptr;
        rglVertex_skin_pair *end = (rglVertex_skin_pair *)group.f_10;
        for (rglVertex_skin_pair *it = begin; it != end; it++)
        {
            int vertex = it->vertex;
            float *slot = &weights[vertex * 4];
            for (int j = 0; j < 4; j++)
            {
                if (slot[j] <= 1e-05f)
                {
                    slot[j] = it->weight;
                    slot_bones[j][vertex] = group.m_group;
                    break;
                }
            }
        }
    }

    corner_skin.resize(face_corners.size());
    for (size_t i = 0; i < face_corners.size(); i++)
    {
        rglCorner &corner = face_corners[i];
        rglCorner_skin_data &data = corner_skin[i];
        int vertex = (unsigned short)corner.s;
        float sum = 0.0f;
        for (int j = 0; j < 4; j++)
        {
            int bone = slot_bones[j][vertex];
            data.weight[j] = weights[vertex * 4 + j];
            data.bone[j] = (unsigned char)bone;
            sum += data.weight[j];
        }
        if (sum < 1.0f)
            data.weight[0] += 1.0f - sum;
        else if (sum > 1.0005f)
        {
            float scale = 1.0f / sum;
            for (int j = 0; j < 4; j++)
                data.weight[j] *= scale;
        }
    }

    delete[] weights;
    delete[] bone_0;
    delete[] bone_1;
    delete[] bone_2;
    delete[] bone_3;
}

// A level-of-detail mesh group; owns its meshes.
class rglMesh_lod
{
  public:
    ~rglMesh_lod();

    void render(rglRender_context *ctx, rglMatrix_frame const &frame);

    void transform_matrix_to_parent(rglMatrix_frame frame);

    void insert_mesh_lod_copy(rglMesh_lod const &src, int a, rglMatrix_frame const &frame,
                              unsigned int const &b);

    void deform_to_time(float const &time);

    std::vector<rglMesh *> meshes;
};

class rglMeta_mesh
{
  public:
    rglMeta_mesh();
    ~rglMeta_mesh();
    float get_current_deform_animation_frame();
    void start_deform_animation(int state, float a, float b, float period);
    float get_current_deform_animation_progress();
    void clear_mesh_links_nomaterial();
    void tick_particle_systems(rglEntity *entity, float const &dt, rglMatrix_frame const &frame);
    void render(rglRender_context *ctx, rglMatrix_frame const &frame);
    void set_base_to_morph(float const &time);

    float m_deform_a;      // 0x00
    float m_deform_b;      // 0x04
    float m_deform_period; // 0x08
    int m_deform_state;    // 0x0c 0: inactive, 1: play once, 2: loop
    float m_deform_start;  // 0x10
    rglMesh_bounds bounds; // 0x14
    rglMesh_lod lods[5];   // 0x48 meshes of each level of detail
    int num_lods;          // 0xc0
    int cur_lod;           // 0xc4

    void set_vertex_color(int color);
    void set_material(rglMaterial *m);

    rglMatrix_frame frame; // 0xc8 placement on the bone it is attached to
    int visibility_mask;   // 0x108 0: hidden
    char pad_10c[0x110 - 0x10c];
    rglString name; // 0x110
};

// Paints every vertex corner of every LOD mesh with `color`, marking each mesh's
// face data dirty. Meshes without their own faces first copy theirs from the
// base mesh via ensure_local() (not reconstructed yet: left undefined so the
// call site stays real).
inline void rglMeta_mesh::set_vertex_color(int color)
{
    for (int i = 0; i < num_lods; i++)
    {
        std::vector<rglMesh *> &meshes = lods[i].meshes;
        std::vector<rglMesh *>::iterator it = meshes.begin();
        while (it < meshes.end())
        {
            rglMesh *mesh = *it;
            if (!mesh->has_own_faces)
                mesh->ensure_local();
            std::vector<rglCorner> &corners = mesh->face_corners;
            for (size_t k = 0; k < corners.size(); k++)
                corners[k].u0 = color;
            mesh->f_2cc = true;
            ++it;
        }
    }
}

// WBRE_EQUIV _ZN12rglMeta_mesh12set_materialEP11rglMaterial: same per-mesh material/refcount/face-data update, but GCC reloads num_lods and each LOD's vector end in the original (they are hoisted here after the inline set_material body is visible), so the loop is 30B shorter (409 vs 439)
inline void rglMeta_mesh::set_material(rglMaterial *m)
{
    for (int i = 0; i < num_lods; i++)
    {
        std::vector<rglMesh *> &meshes = lods[i].meshes;
        std::vector<rglMesh *>::iterator it = meshes.begin();
        while (it < meshes.end())
        {
            (*it)->set_material(m);
            ++it;
        }
    }
}

inline rglMeta_mesh::rglMeta_mesh()
{
    num_lods = 0;
    frame.identity();
    visibility_mask = 0xffff;
    cur_lod = 0;
    m_deform_state = 0;
}

// The two mesh-owning destructors: ~rglMeta_mesh clears the active lods' meshes
// (leaving shared ones alone) and then the compiler destroys the rest of the
// object (the name, then every lod's mesh vector). They live here rather than in
// rgl_mesh_lod.h because rglEntity's destructor has to inline them.
inline rglMesh_lod::~rglMesh_lod()
{
    rgl_delete_elements(meshes);
}

static inline void clear_meshes(rglMesh_lod &lod)
{
    size_t j = 0;
    while (j < lod.meshes.size())
    {
        if (lod.meshes[j] && !lod.meshes[j]->is_shared)
            delete lod.meshes[j];
        lod.meshes[j] = 0;
        j++;
    }
    lod.meshes.clear();
}

// WBRE_EQUIV _ZN12rglMeta_meshD2Ev: see D1
// WBRE_EQUIV _ZN12rglMeta_meshD1Ev: same loops, but the standalone body keeps the lod cursor
// off the end field and allocates registers differently (inlined in clear_all it is close)
inline rglMeta_mesh::~rglMeta_mesh()
{
    for (int i = 0; i < num_lods; i++)
        clear_meshes(lods[i]);
}

// Paints `color` onto the vertices of `mesh` (placed at `frame`) around `pos`.
void spray_color_mesh(rglMesh *mesh, const rglMatrix_frame &frame, const rglVec3 &pos, const float &size,
                      const float &strength, const rglVec3 &color);

// Meshes and meta meshes drawn together.
static inline bool has_animated_texture(const std::vector<rglMesh *> &meshes,
                                        const std::vector<rglMeta_mesh *> &meta_meshes)
{
    for (size_t i = 0; i < meshes.size(); i++)
        if (meshes[i]->has_animated_texture())
            return true;
    for (size_t i = 0; i < meta_meshes.size(); i++)
    {
        const std::vector<rglMesh *> &lod = meta_meshes[i]->lods[meta_meshes[i]->cur_lod].meshes;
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

// Runs an object's deleting destructor (vtable slot 1): the classes of the
// polymorphic handles an entity owns are not visible in this header.
typedef void (*rglDeletingDestructor)(void *);

inline void rglDeleteOpaque(void *object)
{
    if (object)
    {
        void *const *vtable = *static_cast<void *const *const *>(object);
        reinterpret_cast<rglDeletingDestructor *>(const_cast<void **>(vtable))[1](object);
    }
}

// Swaps the shape of an entity's physics body. hkpRigidBody::setShape is
// vtable slot 5; the Havok classes are opaque outside the physics manager.
typedef void (*rglPhysics_set_shape_fn)(void *, hkpShape *);

inline void rglPhysics_set_shape(void *physics_entity, hkpShape *shape)
{
    void *const *vtable = *static_cast<void *const *const *>(physics_entity);
    reinterpret_cast<rglPhysics_set_shape_fn *>(const_cast<void **>(vtable))[5](physics_entity, shape);
}

// A rglBody_part seen through the subset of its vtable the base entity uses:
// scale_body +0x40, set_frame +0x48, box_min +0x58, box_max +0x60 (rgl_body_part.h
// is deliberately not included: with its inline bodies visible GCC speculates
// devirtualised calls in change_frame_and_scale's loop).
class rglEntity_shape
{
  public:
    virtual ~rglEntity_shape() {}
    virtual void vf0() = 0;
    virtual void vf1() = 0;
    virtual void vf2() = 0;
    virtual void vf3() = 0;
    virtual void vf4() = 0;
    virtual void vf5() = 0;
    virtual void scale_body(const rglVec3 &s) = 0;
    virtual void set_frame(const rglMatrix_frame &frame) = 0;
    virtual void vf9() = 0;
    virtual rglVec3 *box_min() = 0;
    virtual rglVec3 *box_max() = 0;
};

class rglEntity
{
  public:
    // f_160/f_168 are polymorphic handles whose classes are not visible here; the
    // entity owns them and releases each through its own deleting destructor.
    // WBRE_EQUIV _ZN9rglEntityD1Ev: same teardown in the same order (mesh list, meta mesh list,
    // shape, the two opaque handles, the physics body, then the three vectors' storage); the
    // original spills this to [rsp+8] and reloads it around every block while GCC keeps it in r12,
    // which also changes the block layout of the f_a8/f_160/f_168 guards (745 vs 827 bytes)
    // WBRE_EQUIV _ZN9rglEntityD2Ev: identical body to D1 (rglEntity has no base subobject)
    virtual ~rglEntity() __attribute__((noinline))
    {
        if (meshes.size())
        {
            for (size_t i = 0; i < meshes.size(); i++)
                delete meshes[i];
            meshes.clear();
        }
        if (meta_meshes.size())
        {
            for (size_t i = 0; i < meta_meshes.size(); i++)
                if (meta_meshes[i])
                    delete meta_meshes[i];
            meta_meshes.clear();
        }
        delete f_a8;
        f_a8 = 0;
        rglDeleteOpaque(f_160);
        f_160 = 0;
        rglDeleteOpaque(f_168);
        f_168 = 0;
        if (physics_entity && rgl_physics_manager.f_30)
        {
            rgl_physics_manager.remove_entity((hkpEntity *)physics_entity);
            physics_entity = 0;
        }
    }
    virtual int entity_type() const
    {
        return 0;
    }
    virtual rglString entity_type_name() const
    {
        return rglString("entity");
    }
    // WBRE_EQUIV _ZN9rglEntity5startEv: identical stores and virtual calls; GCC 5.4 assigns the inverse-scale reciprocals to different SSE registers and schedules the frame copy among the divisions (8-byte size difference)
    virtual void start()
    {
        current_frame = initial_frame;
        if (f_a8)
        {
            if (m_scale.x == 1.0f && m_scale.y == 1.0f && m_scale.z == 1.0f)
                f_a8->set_frame(initial_frame);
            else
            {
                rglVec3 inv = {1.0f / m_scale.x, 1.0f / m_scale.y, 1.0f / m_scale.z};
                rglMatrix_frame frame = initial_frame;
                frame.rot_s.x *= inv.x;
                frame.rot_s.y *= inv.x;
                frame.rot_s.z *= inv.x;
                frame.rot_f.z *= inv.y;
                frame.rot_u.z *= inv.z;
                frame.rot_f.x *= inv.y;
                frame.rot_f.y *= inv.y;
                frame.rot_u.x *= inv.z;
                frame.rot_u.y *= inv.z;
                f_a8->set_frame(frame);
            }
            m_box_min = *f_a8->box_min();
            m_box_max = *f_a8->box_max();
        }
        else
        {
            m_box_min = initial_frame.o;
            m_box_max = initial_frame.o;
        }
    }
    virtual void compute_radius();
    virtual const float *radius() const
    {
        return &m_radius;
    }
    // WBRE_EQUIV _ZN9rglEntity10set_radiusERKfb: same six stores in the same order; the
    // original hoists the 0xfc load above the first pair of stores, which shifts the SSE
    // register/schedule (2 bytes longer), semantics identical.
    virtual void set_radius(const float &r, bool update_bounds)
    {
        float value = r;
        m_radius = value;
        if (update_bounds)
        {
            f_e4.x = f_f4.x + value;
            f_d4.x = f_f4.x - value;
            f_e4.y = f_f4.y + value;
            f_d4.y = f_f4.y - value;
            f_e4.z = f_f4.z + value;
            f_d4.z = f_f4.z - value;
        }
    }
    virtual void tick(float)
    {
        current_frame = initial_frame;
        f_172 = f_171;
        f_171 = false;
    }
    virtual void pre_tick(const float &dt) {}
    virtual void set_lod_quality(const float &q)
    {
        lod_quality = q;
    }
    virtual void render(rglRender_context *ctx, rglRender_prerequisites &prereqs);
    virtual void calculate_current_lod_quality(const rglVec3 &camera);
    virtual int re_plot_body() const
    {
        return 0;
    }
    virtual int plot_individual_body_parts() const
    {
        return 0;
    }
    virtual rglVec3 *position()
    {
        return &initial_frame.o;
    }
    virtual rglVec3 *box_max()
    {
        return &m_box_max;
    }
    virtual rglVec3 *box_min()
    {
        return &m_box_min;
    }
    virtual bool frame_changed()
    {
        return f_171 || f_172 || f_158;
    }
    virtual void read(rglIO_Stream &stream);
    virtual void write(rglIO_Stream &stream) const {}
    virtual void set_shadow(int shadow)
    {
        flags = shadow | (flags & 0xfffffffc);
    }
    virtual void clear_meshes();
    virtual void set_initial_frame(rglMatrix_frame const &frame)
    {
        initial_frame = frame;
    }
    virtual void reset_frame(rglMatrix_frame const &frame)
    {
        initial_frame = frame;
        f_171 = true;
    }
    // WBRE_EQUIV _ZN9rglEntity27set_initial_frame_and_scaleERK15rglMatrix_frameRK7rglVec3: register allocation only (target keeps this in rbx/scale in rdx before the call and structures the lod loop from its begin field; ours uses rdi/rbp, with the same guards, order and stores; 16 bytes shorter)
    virtual void set_initial_frame_and_scale(rglMatrix_frame const &frame, const rglVec3 &scale)
    {
        initial_frame = frame;
        m_scale = scale;
        initial_frame.apply_scale_local(scale);
        compute_radius();
        bool negative = scale.x * scale.y * scale.z < 0.0f;
        if (meshes.size())
        {
            rglMesh **mesh = &*meshes.begin();
            do
            {
                if (*mesh && (*mesh)->f_170 != 2)
                    (*mesh)->f_170 = negative;
                mesh++;
            } while (mesh != &*meshes.end());
        }
        if (meta_meshes.size())
        {
            rglMeta_mesh **meta = &*meta_meshes.begin();
            do
            {
                int n = (*meta)->num_lods;
                for (int j = 0; j < n; j++)
                {
                    rglMesh_lod &lod = (*meta)->lods[j];
                    if (lod.meshes.size())
                    {
                        rglMesh **mesh = &*lod.meshes.begin();
                        do
                        {
                            if ((*mesh)->f_170 != 2)
                                (*mesh)->f_170 = negative;
                            mesh++;
                        } while (mesh != &*lod.meshes.end());
                    }
                }
                meta++;
            } while (meta != &*meta_meshes.end());
        }
    }
    // The scale test is written as !(fabs < 0.01) so a NaN component counts as a change, which is what
    // the binary's unordered comparison does.
    // WBRE_EQUIV _ZN9rglEntity22change_frame_and_scaleERK15rglMatrix_frameRK7rglVec3: identical frame copy, scale test, per-body-part scale_body/set_frame, physics shape swap and row scaling; only codegen differs (this/scale live in rbx/r12 instead of rbx/rbp, the frame is 8 bytes smaller, the y test folds into the z test's block and the loop's index/limit registers are swapped)
    virtual void change_frame_and_scale(rglMatrix_frame const &frame, const rglVec3 &scale)
    {
        initial_frame = frame;
        if (!(fabsf(m_scale.x - scale.x) < 0.01f) || !(fabsf(m_scale.y - scale.y) < 0.01f) ||
            !(fabsf(m_scale.z - scale.z) < 0.01f))
        {
            for (size_t i = 0; i < body_parts.size(); i++)
            {
                float rx = scale.x / m_scale.x;
                float ry = scale.y / m_scale.y;
                float rz = scale.z / m_scale.z;
                rglVec3 ratio;
                ratio.x = rx;
                ratio.y = ry;
                ratio.z = rz;
                rglEntity_shape *part = (rglEntity_shape *)body_parts[i];
                part->scale_body(ratio);
                part->set_frame(frame);
            }
            if (physics_entity && rgl_physics_manager.f_30)
            {
                hkpShape *shape = rglPhysicsManager::get_body_shape((rglBody_part *)body_parts[0], frame);
                rglPhysics_set_shape(physics_entity, shape);
            }
        }
        m_scale = scale;
        const float *sf = &scale.x;
        initial_frame.rot_s.x *= sf[0];
        initial_frame.rot_s.y *= sf[0];
        initial_frame.rot_s.z *= sf[0];
        initial_frame.rot_f.x *= sf[1];
        initial_frame.rot_f.y *= sf[1];
        initial_frame.rot_f.z *= sf[1];
        initial_frame.rot_u.x *= sf[2];
        initial_frame.rot_u.y *= sf[2];
        initial_frame.rot_u.z *= sf[2];
        f_171 = true;
    }

    bool has_animated_texture() const;
    void remove_meta_mesh(rglMeta_mesh *mesh);
    int pre_process_entity_for_textures(const rglVec3 &pos) const;

    rglScene *m_scene; // 0x008
    int m_index;       // 0x010 within the scene
    int owner_no;      // 0x014 e.g. the mission object
    int owner_type;    // 0x018 12: mission object
    char pad_1c[0x28 - 0x1c];
    rglMatrix_frame current_frame;           // 0x028
    rglMatrix_frame initial_frame;           // 0x068
    rglEntity_shape *f_a8;                   // 0x0a8 collision shape (virtual destructor in dtor)
    rglVec3 m_box_min;                       // 0x0b0
    rglVec3 m_box_max;                       // 0x0c0
    float f_d0;                              // 0xd0 scales the sun frame's up axis into its origin
    rglVec3 f_d4;                            // 0x0d4
    rglVec3 f_e4;                            // 0x0e4
    rglVec3 f_f4;                            // 0x0f4
    float m_radius;                          // 0x104
    std::vector<rglMeta_mesh *> meta_meshes; // 0x108
    std::vector<rglMesh *> meshes;           // 0x120
    std::vector<rglBody_part *> body_parts;  // 0x138 collision parts
    void *physics_entity;                    // 0x150
    bool f_158;                              // 0x158
    bool f_159;                              // 0x159 set when a static body part with flag 0x20000 is added
    void *f_160;                             // 0x160 polymorphic
    void *f_168;                             // 0x168 polymorphic
    bool f_170;                              // 0x170
    bool f_171;                              // 0x171
    bool f_172;                              // 0x172
    char pad_173;                            // 0x173
    float lod_quality;                       // 0x174
    int flags;                               // 0x178 bits 4..7: fixed level of detail + 1 (0: by distance)
    rglVec3 m_scale;                         // 0x17c
    char pad_18c[4];                         // 0x18c
    void *m_at_0x190;                        // 0x190
    int f_198;                               // 0x198 cleared by Party::start_up
    int f_19c;                               // 0x19c cleared by Party::start_up
    int f_1a0;                               // 0x1a0 cleared by Party::start_up
    int f_1a4;                               // 0x1a4
    rglEntity *m_move_on; // 0x1a8 entity this one is moved on (cleared by reset_move_on_entity_pointer)
    char pad_1b0[0x1d8 - 0x1b0];
    int f_1d8; // 0x1d8 cleared with the render-target material at the end of tick
    char pad_1dc[0x2f0 - 0x1dc];
    rglMaterial *f_2f0; // 0x2f0 render-target material returned to rgl_rm in tick
    // The object ends at 0x318: the particle system list and the fields past it
    // (f_330 and the type-9 body) belong to rglStrategic_entity, whose destructor
    // is the one that releases them.
    char pad_2f8[0x318 - 0x2f8];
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

inline bool rgl_compare_meshes_to_abc(rglMesh const *a, rglMesh const *b)
{
    return (unsigned int)strcmp(a->m_name.char_p(), b->m_name.char_p()) >> 31;
}

#endif
