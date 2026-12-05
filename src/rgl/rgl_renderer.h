// rglRenderer: the main renderer class with postFX support.

#ifndef WBRE_RGL_RENDERER_H
#define WBRE_RGL_RENDERER_H

#include "rgl_resource_manager.h"
#include "rgl_string.h"
#include "rgl_render_context.h"
#include "rgl_render.h"
#include "rgl_graphics_context.h"
#include "rgl_texture.h"
#include "rgl_gl_common.h"

#include <map>
#include <string>
#include <vector>

class rglMesh;

struct rglRender_postFX_Node
{
    rglTexture *m_texture; // 0x00
    int m_width;           // 0x08
    int m_height;          // 0x0c
    rglString m_name;      // 0x10
    int m_at_0xa8;         // 0xa8
    int m_at_0xac;         // 0xac
    int m_at_0xb0;         // 0xb0
    int m_at_0xb4;         // 0xb4
    int m_at_0xb8;         // 0xb8
    int m_at_0xbc;         // 0xbc
    int m_at_0xc0;         // 0xc0 reference count / frame counter
    int m_at_0xc4;         // 0xc4

    char create(rglString const &name, int w, int h, _D3DFORMAT fmt, bool b, rglTexture *texture)
    {
        m_name = name;
        m_at_0xa8 = 0;
        if (m_texture)
        {
            rgl_rm.return_render_target_texture(m_texture);
            m_texture = 0;
        }
        m_at_0xc4 = 0;
        m_width = w;
        m_height = h;
        if (fmt != _D3DFMT_none)
        {
            rglTexture *rt = rgl_rm.get_free_render_target_texture(w, h, fmt, 1, b, D3DMULTISAMPLE_NONE);
            m_texture = rt;
            if (rt == 0)
            {
                rgl_error("cannot get postFX render target w:%d h:%d", w, h);
                return 0;
            }
            rt->m_flags = 0x300000;
            if (!rt->m_loaded)
            {
                rt->restore_Imp();
                return m_texture ? (char)m_texture->m_loaded : 1;
            }
            return (char)rt->m_loaded;
        }
        if (texture)
        {
            char loaded = texture->m_loaded;
            m_texture = texture;
            return loaded;
        }
        if (m_texture)
        {
            rgl_rm.return_render_target_texture(m_texture);
            m_texture = 0;
        }
        return 1;
    }

    ~rglRender_postFX_Node()
    {
        if (m_texture)
        {
            rgl_rm.return_render_target_texture(m_texture);
            m_texture = 0;
        }
    }
};

class rglRenderer
{
  public:
    bool set_render_target(rglTexture *rt, rglTexture *depth, int mode);
    bool render_all(rglRender_context *ctx);
    void draw_fullscreen_quad();
    void draw_postFX_node(const rglRender_context *ctx, rglRender_postFX_Node *node);
    void restore_resources()
    {
        m_d6b0 = 0;
        m_d6b4 = 0;
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glDepthMask(1);
        glClear(0x4100);
        if (rgl_gc.m_at_0x270 != 0 && !rgl_gc.m_at_0x270->m_depth_mask)
            glDepthMask(0);
        ++m_c8f8;
        m_58 = rgl_rm.get_shader(rglString("render_to_depth_shader"), true);
        m_60 = rgl_rm.get_shader(rglString("render_to_depth_skin_shader"), true);
        m_68 = rgl_rm.get_shader(rglString("render_to_depth_biased_shader"), true);
        m_70 = rgl_rm.get_shader(rglString("render_character_shadow"), true);
        m_78 = rgl_rm.get_shader(rglString("render_character_shadow_with_skin"), true);
        m_80 = rgl_rm.get_shader(rglString("render_to_light_depth_shader"), true);
        m_88 = rgl_rm.get_shader(rglString("render_to_light_depth_skin_shader"), true);
        m_d6b8 = 0;
        m_d6c0 = 0;
        m_d6c8 = -1;
        m_cacc = 3;
        m_14 = -1;
        m_18 = -1;
        m_20 = -1;
        m_10 = 0;
    }
    void restore_hardcoded_fxs();
    void restore_hardcoded_fxs_Imp();
    void return_postFX_nodes_rt();
    bool create_postFX_nodes(int w, int h, bool a, bool b);
    void reset_postfx_editor_vector(bool from_selected);
    void prepare_render_contexts(unsigned int const &count);
    void add_render_context_to_this_frame(rglRender_context *ctx);
    void add_mesh_to_render(rglRender_context *ctx, rglMesh *mesh);
    void restore_PostFX_Pipeline(rglRender_context *ctx, _D3DMULTISAMPLE_TYPE &msaa);
    void get_world_matrix(const rglRender_context *ctx, const rglRender_rec *rec, rglMatrix_frame *out);
    void update_postFX_nodes(rglRender_context *ctx, bool b);
    void check_dof_blur_node(rglRender_context *ctx, float const &blur);

    // Drop last frame's render contexts.
    void clear_active_contexts()
    {
        for (size_t i = 0; i < m_active_contexts.size(); i++)
            m_active_contexts[i]->end_frame();
        m_active_contexts.clear();
        m_c8d8 = 0;
        m_c8dc = 0;
    }

    int m_0;                                            // 0x00
    int m_4;                                            // 0x04
    int m_8;                                            // 0x08
    int m_c;                                            // 0x0c
    int m_10;                                           // 0x10
    int m_14;                                           // 0x14
    int m_18;                                           // 0x18
    char pad_1c[4];                                     // 0x1c
    int m_20;                                           // 0x20
    char pad_24[0x58 - 0x24];                           // 0x24
    rglShader *m_58;                                    // 0x58
    rglShader *m_60;                                    // 0x60
    rglShader *m_68;                                    // 0x68
    rglShader *m_70;                                    // 0x70
    rglShader *m_78;                                    // 0x78
    rglShader *m_80;                                    // 0x80
    rglShader *m_88;                                    // 0x88
    rglTexture *m_90;                                   // 0x90
    char pad_98[0xc0 - 0x98];                           // 0x98
    char m_contexts[0xc800];                            // 0xc0 (128 * 0x320 = 0xc800, ends 0xc8c0)
    char pad_c8c0[0xc8d8 - 0xc8c0];                     // 0xc8c0
    int m_c8d8;                                         // 0xc8d8
    int m_c8dc;                                         // 0xc8dc
    std::vector<rglRender_context *> m_active_contexts; // 0xc8e0
    int m_c8f8;                                         // 0xc8f8
    char pad_c8fc[0xc9c0 - 0xc8fc];                     // 0xc8fc
    rglCritical_section shader_script_params_cs;        // 0xc9c0
    char pad_c9f8[0xc9f8 - 0xc9c0 - sizeof(rglCritical_section)];
    std::map<std::string, int> m_shader_script_params_int;               // 0xc9f8
    std::map<std::string, float> m_shader_script_params_float;           // 0xca28
    std::map<std::string, rglVec3> m_shader_script_params_vec3;          // 0xca58
    std::map<std::string, rglMatrix_frame> m_shader_script_params_frame; // 0xca88
    char pad_cab8_[0xcab8 - 0xcab8];
    rglOpenGL_effect *m_cab8;              // 0xcab8
    rglOpenGL_effect *m_cac0;              // 0xcac0
    int m_cac8;                            // 0xcac8
    int m_cacc;                            // 0xcacc
    rglTexture *m_cad0;                    // 0xcad0
    char pad_cad8[0xcb98 - 0xcad8];        // 0xcad8
    rglTexture *m_cb98;                    // 0xcb98
    char pad_cc00[0xcc60 - 0xcba0];        // 0xcba0
    rglTexture *m_cc60;                    // 0xcc60
    char pad_cc68[0xcd28 - 0xcc68];        // 0xcc68
    rglTexture *m_cd28;                    // 0xcd28
    char pad_cd30[0xcdf0 - 0xcd30];        // 0xcd30
    rglTexture *m_cdf0;                    // 0xcdf0
    char pad_cdf8[0xceb8 - 0xcdf8];        // 0xcdf8
    rglTexture *m_ceb8;                    // 0xceb8
    char pad_cec0[0xcfa0 - 0xcec0];        // 0xcec0
    rglTexture *m_cfa0;                    // 0xcfa0
    char pad_cfa8[0xd060 - 0xcfa8];        // 0xcfa8
    int m_d060;                            // 0xd060
    char pad_d064[0xd068 - 0xd064];        // 0xd064
    rglTexture *m_d068;                    // 0xd068
    char pad_d070[0xd128 - 0xd070];        // 0xd070
    int m_d128;                            // 0xd128
    rglTexture *m_d130;                    // 0xd130
    char pad_d138[0xd1f8 - 0xd138];        // 0xd138
    rglTexture *m_d1f8;                    // 0xd1f8
    char pad_d200[0xd2c0 - 0xd200];        // 0xd200
    rglTexture *m_d2c0;                    // 0xd2c0
    char pad_d2c8[0xd388 - 0xd2c8];        // 0xd2c8
    rglTexture *m_d388;                    // 0xd388
    char pad_d390[0xd450 - 0xd390];        // 0xd390
    rglRender_postFX_Node m_dof_blur_node; // 0xd450
    int m_d518;                            // 0xd518
    char pad_d51c[0xd538 - 0xd51c];        // 0xd51c
    rglRender_context **m_d538;            // 0xd538
    rglRender_context **m_d540;            // 0xd540
    char pad_d548[0xd550 - 0xd548];        // 0xd548
    float m_d550;                          // 0xd550
    int m_d554;                            // 0xd554
    int m_d558;                            // 0xd558
    int m_d55c;                            // 0xd55c
    float m_d560;                          // 0xd560
    float m_d564;                          // 0xd564
    float m_d568;                          // 0xd568
    float m_d56c;                          // 0xd56c
    float m_d570;                          // 0xd570
    float m_d574;                          // 0xd574
    float m_d578;                          // 0xd578
    float m_d57c;                          // 0xd57c
    float m_d580;                          // 0xd580
    float m_d584;                          // 0xd584
    float m_d588;                          // 0xd588
    float m_d58c;                          // 0xd58c
    float m_d590;                          // 0xd590
    float m_d594;                          // 0xd594
    float m_d598;                          // 0xd598
    float m_d59c;                          // 0xd59c
    float m_d5a0;                          // 0xd5a0
    float m_d5a4;                          // 0xd5a4
    float m_d5a8;                          // 0xd5a8
    float m_d5ac;                          // 0xd5ac
    float m_d5b0;                          // 0xd5b0
    float m_d5b4;                          // 0xd5b4
    float m_d5b8;                          // 0xd5b8
    float m_d5bc;                          // 0xd5bc
    float m_d5c0;                          // 0xd5c0
    float m_d5c4;                          // 0xd5c4
    float m_d5c8;                          // 0xd5c8
    float m_d5cc;                          // 0xd5cc
    char pad_d5d0[0xd6a4 - 0xd5d0];        // 0xd5d0
    int m_d6a4;                            // 0xd6a4
    _D3DMULTISAMPLE_TYPE m_d6a8;           // 0xd6a8
    bool m_d6ac;                           // 0xd6ac
    char pad_d6ad[0xd6b0 - 0xd6ad];        // 0xd6ad
    int m_d6b0;                            // 0xd6b0
    int m_d6b4;                            // 0xd6b4
    rglTexture *m_d6b8;                    // 0xd6b8 current color target
    rglTexture *m_d6c0;                    // 0xd6c0 current depth target
    int m_d6c8;                            // 0xd6c8 current target mode
};

void update_sun_flare_entity(const rglRender_context *ctx, rglMatrix_frame *frame,
                             rglMesh::rglRender_rec_copy_data *data);

// WBRE_EQUIV _ZN11rglRenderer16get_world_matrixEPK17rglRender_contextPK13rglRender_recP15rglMatrix_frame: identical branch logic (frame copy / type-1 orthonormal basis build / projection copy / sun-flare fallback) and final w component stores; GCC orders the type-0 material-flag test after the frame copy and arranges the frame/w scratch slots differently (1265 vs 1244 bytes)
inline void rglRenderer::get_world_matrix(const rglRender_context *ctx, const rglRender_rec *rec,
                                          rglMatrix_frame *out)
{
    rglMesh::rglRender_rec_copy_data *c = rec->copy;
    rglMatrix_frame m;

    if (c->type == 0)
    {
        m = c->frame;
        if (c->material->flags & 0x20000)
        {
            m.o.x = ctx->m_camera_pos.x;
            m.o.y = ctx->m_camera_pos.y;
            m.o.z = ctx->m_camera_pos.z * 0.75f;
        }
    }
    else if (c->type == 1)
    {
        rglVec3 n = c->frame.rot_u;
        float len = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
        if (len > 1e-10f)
        {
            float inv = 1.0f / len;
            n.x *= inv;
            n.y *= inv;
            n.z *= inv;
        }
        else
        {
            n.x = 0.0f;
            n.y = 1.0f;
            n.z = 0.0f;
        }

        rglVec3 rf = cross(n, ctx->m_proj.rot_s);
        rglVec3 rs = cross(rf, n);

        float ls = sqrtf(c->frame.rot_s.x * c->frame.rot_s.x + c->frame.rot_s.y * c->frame.rot_s.y +
                         c->frame.rot_s.z * c->frame.rot_s.z);
        float lf = sqrtf(c->frame.rot_f.x * c->frame.rot_f.x + c->frame.rot_f.y * c->frame.rot_f.y +
                         c->frame.rot_f.z * c->frame.rot_f.z);

        rs.x *= ls;
        rs.y *= ls;
        rs.z *= ls;
        rf.x *= lf;
        rf.y *= lf;
        rf.z *= lf;

        m.rot_s = rs;
        m.rot_f = rf;
        m.rot_u = c->frame.rot_u;
        m.o = c->frame.o;
    }
    else if (c->type == 2)
    {
        m.rot_s = ctx->m_proj.rot_s;
        m.rot_f = ctx->m_proj.rot_f;
        m.rot_u = ctx->m_proj.rot_u;
        m.o = c->frame.o;
    }
    else
    {
        update_sun_flare_entity(ctx, &m, c);
    }

    m.rot_s.w = 0.0f;
    m.rot_f.w = 0.0f;
    m.rot_u.w = 0.0f;
    m.o.w = 1.0f;
    *out = m;
}

extern rglRenderer rgl_renderer;

#endif
