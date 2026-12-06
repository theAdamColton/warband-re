// Reconstructed rglResource_manager: the resource cache. The layout is pinned
// to the disassembly; m_mesh_index_in_order is a 256-entry int table at 0x70
// indexed by first character, and m_shader_objects is a pointer vector at 0x4a8.

#ifndef WBRE_RGL_RESOURCE_MANAGER_H
#define WBRE_RGL_RESOURCE_MANAGER_H

#include <list>
#include <vector>

#include "rgl_gl_common.h"
#include "rgl_string.h"

class rglResource;
class rglTexture;
class rglMesh;
class rglMesh_lod;
class rglMaterial;
class rglMeta_mesh;
class rglString;
class rglIO_text_stream;
class rglOpenGL_effect;
class rglSkeleton_model;
class rglShader;
struct rglRender_postFX_Node;

// A file read wholesale into memory for the on-demand texture loader: a
// loaded flag, the source name, and the buffer its bytes live in.
struct InMemoryFileData
{
    char is_loaded;    // 0x00
    char pad_01[7];    // 0x01
    rglString name;    // 0x08
    void *data;        // 0xa0
    unsigned int size; // 0xa8 file length in bytes
    rglTexture *owner; // 0xb0 texture that queued this file
};

enum rglResource_type
{
    RGL_RESOURCE_TYPE_NONE = 0,
    RGL_RESOURCE_TYPE_1 = 1,
    RGL_RESOURCE_TYPE_2 = 2,
    RGL_RESOURCE_TYPE_3 = 3,
    RGL_RESOURCE_TYPE_4 = 4,
    RGL_RESOURCE_TYPE_9 = 9,
};

class rglResource_manager
{
    friend class rglShadowmap;
    friend struct rglRender_postFX_Node;
    friend class rglHLSLTechnique;
    friend int on_demand_texture_loader(void *);
    friend void rgl_wait_for_all_textures(int);
    friend void directly_exiting();
    friend class rglPhysicsManager;
    friend class rglRenderer;
    friend class rglTexture;
    friend class rglMesh;
    friend class Tableau_manager;

  public:
    rglResource_manager();
    ~rglResource_manager();
    void reset();
    void add_full_loaded_texture(rglTexture *texture);
    void return_render_target_texture(rglTexture *texture);
    void return_depth_stencil_surface(rglTexture *texture);
    void return_render_target_material(rglMaterial *material);
    void delete_shaders();
    void delete_special_chunks(std::vector<rglResource *> &resources, rglResource_type type);
    void restore_hlsl_techniques();
    void update_shader_quality();
    int restore_resources(rglOpenGL_effect *effect);
    void validate_core_textures(rglString const &name);
    void invalidate_hlsl_techniques();
    int garbage_collect_render_target_textures(bool b);
    void *get_body(rglString const &name);
    void *get_skeleton_anim(rglString const &name);
    void delete_render_target_texture(rglTexture *texture);
    void delete_render_target_material(rglMaterial *material);
    int invalidate_resources();
    void update_full_loaded_textures();
    int texture_deleter_step(long long const &delta_msec);
    int delete_resources();
    void load_module();
    int texture_loader_step();
    int texture_creator_step(int const &num_files);
    rglMesh *new_mesh(rglString const &name);
    unsigned long long get_total_rt_memory_usage(rglIO_text_stream &stream);
    void update_shader_quality_Imp();
    int update_resources_on_file(rglString const &name, int const &flag);
    rglMeta_mesh *create_meta_mesh_copy(rglString const &name, bool b);
    rglMeta_mesh *create_meta_mesh_copy_with_lods(rglString const &name, rglMesh_lod *lods, int num_lods,
                                                  bool b);
    rglMeta_mesh *get_reference_meta_mesh(rglString const &name);
    rglMesh *get_sphere_mesh();
    // Shares the 0x5e0 cache slot with get_sphere_mesh() (the target reads and
    // writes the same member from both).
    rglMesh *get_detailed_sphere_mesh();
    rglMesh *get_detailed_cylinder_mesh();
    rglMesh *get_capsule_mesh();
    rglTexture *get_free_depth_stencil_surface(int w, int h, _D3DFORMAT fmt, _D3DMULTISAMPLE_TYPE ms);
    int get_first_mesh_index_in_order(char const &c);
    int init_resources(int type, rglString const &name, int const &index);
    static int get_texture_degradation_level(int level);
    void init_shaders();
    void update_meshes_ordered();
    void remove_gamma_from_mesh_vertex_colors();
    void restore_hlsl_techniques_Imp(rglOpenGL_effect *effect);
    int delete_image_textures();
    rglTexture *get_technique(rglString const &name);
    int delete_image_textures_for_newconfig(bool b1, bool b2);
    void create_hlsl_techniques();
    int init_image_textures();
    void *add_technique(rglString const &name);
    void create_resources_from_stream(rglIO_Stream &stream, rglString const &name, int const &flag, bool b);
    void export_recent_resources_to_stream(rglIO_Stream &stream);

  public:
    rglMaterial *get_material(rglString const &name);
    rglMaterial *get_material_for_mesh(rglString const &material_name, rglString const &mesh_name);
    rglMaterial *get_dynamic_material(rglString const &name, rglString const &shader_name,
                                      unsigned int flags);
    rglMesh *search_mesh(rglString const &name);
    rglMesh *get_mesh(rglString const &name);
    std::vector<rglMesh *> get_mesh_and_lods_with_name(rglString const &name);
    std::vector<rglMesh *> get_meshes_with_base_name(rglString const &name);
    unsigned int get_meta_mesh_lods(rglString const &name, rglMesh_lod *lods);

#ifdef WBRE_NO_INLINE_GET_DEFAULT_MATERIAL
    __attribute__((noinline))
#endif
    rglMaterial *get_default_material()
    {
        if (!m_default_material)
        {
            rglString name("default");
            m_default_material = get_material(name);
        }
        return m_default_material;
    }

#ifdef WBRE_NO_INLINE_GET_UI_FONT_MATERIAL
    __attribute__((noinline))
#endif
    rglMaterial *get_ui_font_material()
    {
        if (!m_ui_font_material)
        {
            rglString name("ui_font");
            m_ui_font_material = get_material(name);
        }
        return m_ui_font_material;
    }

    rglMaterial *get_ui_font_outline_material()
    {
        if (!m_at_0x5a0)
        {
            rglString name("ui_font_outline");
            m_at_0x5a0 = get_material(name);
        }
        return (rglMaterial *)m_at_0x5a0;
    }

    rglMaterial *get_matte_material()
    {
        if (!m_at_0x5b0)
        {
            rglString name("matte");
            m_at_0x5b0 = get_material(name);
        }
        return (rglMaterial *)m_at_0x5b0;
    }

    rglMaterial *get_ui_font_background_material()
    {
        if (!m_ui_font_background_material)
        {
            rglString name("ui_font_background");
            m_ui_font_background_material = get_material(name);
        }
        return m_ui_font_background_material;
    }

    rglSkeleton_model *get_skeleton_model(rglString const &name);
    rglShader *get_working_shader(rglString const &name);
    rglShader *get_shader(rglString const &name, bool warn);
    rglTexture *get_texture(rglString const &name, bool warn);
    rglTexture *get_dynamic_image_texture(rglString const &name, rglString const &image_name, int flags);

  private:
    void update_material_shaders();
    void process_stream(rglString const &name, int flag, bool b);
    void register_resource(rglResource *resource, rglString const &name, int const &index);
    rglTexture *get_free_render_target_texture(int w, int h, _D3DFORMAT fmt, int a, int b,
                                               _D3DMULTISAMPLE_TYPE ms);
    rglMaterial *get_free_render_target_material(int w, int h, _D3DFORMAT fmt, int x);

    int m_at_0x0;                                       // 0x00
    int m_rt_material_index;                            // 0x04 render target material counter
    int m_at_0x8;                                       // 0x08
    char pad_c[0x10 - 0x0c];                            // 0x0c
    std::vector<rglString> m_at_0x10;                   // 0x10 (24 bytes, ends 0x28)
    std::vector<rglMeta_mesh *> m_meta_meshes;          // 0x28 (24 bytes, ends 0x40)
    std::vector<rglMesh *> m_at_0x40;                   // 0x40 (24 bytes, ends 0x58)
    std::vector<rglMesh *> m_at_0x58;                   // 0x58 (24 bytes, ends 0x70)
    int m_mesh_index_in_order[256];                     // 0x70
    unsigned char m_at_0x470;                           // 0x470 mesh list sorted flag
    char pad_471[0x478 - 0x471];                        // 0x471
    std::vector<rglTexture *> m_rt_textures;            // 0x478 (24 bytes, ends 0x490)
    std::vector<rglTexture *> m_render_target_textures; // 0x490 (24 bytes, ends 0x4a8)
    std::vector<void *> m_shader_objects;               // 0x4a8 (24 bytes, ends 0x4c0)
    std::vector<rglMaterial *> m_at_0x4c0;              // 0x4c0 (24 bytes, ends 0x4d8)
    std::vector<rglMaterial *> m_materials;             // 0x4d8
    std::vector<void *> m_bodies;                       // 0x4f0 (24 bytes, ends 0x508)
    std::vector<rglSkeleton_model *> m_skeleton_models; // 0x508 (24 bytes, ends 0x520)
    std::vector<void *> m_skeleton_anims;               // 0x520 (24 bytes, ends 0x538)
    std::vector<rglTexture *> m_ondemand_textures;      // 0x538 (24 bytes, ends 0x550)
    std::list<rglResource *> m_special_chunks;          // 0x550 (24 bytes, ends 0x568)
    std::vector<void *> m_at_0x568;                     // 0x568 (24 bytes, ends 0x580)
    void *m_at_0x580;                                   // 0x580
    void *m_at_0x588;                                   // 0x588
    rglMaterial *m_default_material;                    // 0x590
    rglMaterial *m_ui_font_material;                    // 0x598
    void *m_at_0x5a0;                                   // 0x5a0
    rglMaterial *m_ui_font_background_material;         // 0x5a8
    void *m_at_0x5b0;                                   // 0x5b0
    void *m_at_0x5b8;                                   // 0x5b8
    void *m_at_0x5c0;                                   // 0x5c0
    void *m_at_0x5c8;                                   // 0x5c8
    void *m_at_0x5d0;                                   // 0x5d0
    rglMesh *m_fallback_mesh;                           // 0x5d8 ("battle_track")
    rglMesh *m_sphere_mesh;                             // 0x5e0
    rglMesh *m_at_0x5e8;                                // 0x5e8
    void *m_at_0x5f0;                                   // 0x5f0
    void *m_at_0x5f8;                                   // 0x5f8
    void *m_at_0x600;                                   // 0x600
    char m_at_0x608;                                    // 0x608
    char pad_609[0x610 - 0x609];                        // 0x609
    rglString m_at_0x610;                               // 0x610
    rglString m_at_0x6a8;                               // 0x6a8 (0x98 bytes, ends 0x740)
    char pad_740[0x744 - 0x740];                        // 0x740
    int m_at_0x744;                                     // 0x744
    char pad_748[0x748 - 0x748];                        // 0x748
    std::vector<rglTexture *> m_core_textures;          // 0x748 (24 bytes, ends 0x760)
    std::vector<rglTexture *> m_full_loaded_textures;   // 0x760 (24 bytes, ends 0x778)
    std::vector<InMemoryFileData *> m_at_0x778;         // 0x778 queued files (24 bytes, ends 0x790)
    std::vector<InMemoryFileData *> m_at_0x790;         // 0x790 files being loaded
    float m_delete_accum;  // 0x7a8 (the target keeps its deleter accumulator here)
    char pad_7ac[0x8];     // 0x7ac
    float m_physics_accum; // 0x7b4 physics accumulator (simulate_physics)
};

// The global resource manager; cleanup() returns textures to it.
extern rglResource_manager rgl_rm;

#endif
