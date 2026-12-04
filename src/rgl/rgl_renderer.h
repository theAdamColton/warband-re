// rglRenderer: the main renderer class with postFX support.

#ifndef WBRE_RGL_RENDERER_H
#define WBRE_RGL_RENDERER_H

#include "rgl_resource_manager.h"
#include "rgl_string.h"
#include "rgl_render_context.h"

#include <vector>

class rglTexture;
class rglMesh;

struct rglRender_postFX_Node
{
    rglTexture *m_texture; // 0x00
    char pad_8[8];
    rglString m_name; // 0x10
    char pad_a8[0xc0 - 0xa8];
    int m_at_0xc0; // 0xc0 reference count / frame counter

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
    void draw_fullscreen_quad();
    void draw_postFX_node(const rglRender_context *ctx, rglRender_postFX_Node *node);
    void restore_resources();
    void restore_hardcoded_fxs();
    void return_postFX_nodes_rt();
    void reset_postfx_editor_vector(bool from_selected);
    void prepare_render_contexts(unsigned int const &count);
    void add_mesh_to_render(rglRender_context *ctx, rglMesh *mesh);
    void restore_PostFX_Pipeline(rglRender_context *ctx, _D3DMULTISAMPLE_TYPE &msaa);

    // Drop last frame's render contexts.
    void clear_active_contexts()
    {
        for (size_t i = 0; i < m_active_contexts.size(); i++)
            m_active_contexts[i]->end_frame();
        m_active_contexts.clear();
        m_c8d8 = 0;
        m_c8dc = 0;
    }

    char pad_0[0x10];                                   // 0x00
    int m_10;                                           // 0x10
    int m_14;                                           // 0x14
    int m_18;                                           // 0x18
    char pad_1c[4];                                     // 0x1c
    int m_20;                                           // 0x20
    char pad_24[0x90 - 0x24];                           // 0x24
    rglTexture *m_90;                                   // 0x90
    char pad_98[0xc0 - 0x98];                           // 0x98
    char m_contexts[0xc800];                            // 0xc0 (128 * 0x320 = 0xc800, ends 0xc8c0)
    char pad_c8c0[0xc8d8 - 0xc8c0];                     // 0xc8c0
    int m_c8d8;                                         // 0xc8d8
    int m_c8dc;                                         // 0xc8dc
    std::vector<rglRender_context *> m_active_contexts; // 0xc8e0
    char pad_c8f8[0xcab8 - 0xc8f8];                     // 0xc8f8
    rglOpenGL_effect *m_cab8;                           // 0xcab8
    rglOpenGL_effect *m_cac0;                           // 0xcac0
    char pad_cac8[0xcacc - 0xcac8];                     // 0xcac8
    int m_cacc;                                         // 0xcacc
    rglTexture *m_cad0;                                 // 0xcad0
    char pad_cad8[0xcb98 - 0xcad8];                     // 0xcad8
    rglTexture *m_cb98;                                 // 0xcb98
    char pad_cc00[0xcc60 - 0xcba0];                     // 0xcba0
    rglTexture *m_cc60;                                 // 0xcc60
    char pad_cc68[0xcd28 - 0xcc68];                     // 0xcc68
    rglTexture *m_cd28;                                 // 0xcd28
    char pad_cd30[0xcdf0 - 0xcd30];                     // 0xcd30
    rglTexture *m_cdf0;                                 // 0xcdf0
    char pad_cdf8[0xceb8 - 0xcdf8];                     // 0xcdf8
    rglTexture *m_ceb8;                                 // 0xceb8
    char pad_cec0[0xcfa0 - 0xcec0];                     // 0xcec0
    rglTexture *m_cfa0;                                 // 0xcfa0
    char pad_cfa8[0xd068 - 0xcfa8];                     // 0xcfa8
    rglTexture *m_d068;                                 // 0xd068
    char pad_d070[0xd128 - 0xd070];                     // 0xd070
    int m_d128;                                         // 0xd128
    rglTexture *m_d130;                                 // 0xd130
    char pad_d138[0xd1f8 - 0xd138];                     // 0xd138
    rglTexture *m_d1f8;                                 // 0xd1f8
    char pad_d200[0xd2c0 - 0xd200];                     // 0xd200
    rglTexture *m_d2c0;                                 // 0xd2c0
    char pad_d2c8[0xd388 - 0xd2c8];                     // 0xd2c8
    rglTexture *m_d388;                                 // 0xd388
    char pad_d390[0xd550 - 0xd390];                     // 0xd390
    float m_d550;                                       // 0xd550
    int m_d554;                                         // 0xd554
    int m_d558;                                         // 0xd558
    int m_d55c;                                         // 0xd55c
    float m_d560;                                       // 0xd560
    float m_d564;                                       // 0xd564
    float m_d568;                                       // 0xd568
    float m_d56c;                                       // 0xd56c
    float m_d570;                                       // 0xd570
    float m_d574;                                       // 0xd574
    float m_d578;                                       // 0xd578
    float m_d57c;                                       // 0xd57c
    float m_d580;                                       // 0xd580
    float m_d584;                                       // 0xd584
    float m_d588;                                       // 0xd588
    float m_d58c;                                       // 0xd58c
    float m_d590;                                       // 0xd590
    float m_d594;                                       // 0xd594
    float m_d598;                                       // 0xd598
    float m_d59c;                                       // 0xd59c
    float m_d5a0;                                       // 0xd5a0
    float m_d5a4;                                       // 0xd5a4
    float m_d5a8;                                       // 0xd5a8
    float m_d5ac;                                       // 0xd5ac
    float m_d5b0;                                       // 0xd5b0
    float m_d5b4;                                       // 0xd5b4
    float m_d5b8;                                       // 0xd5b8
    float m_d5bc;                                       // 0xd5bc
    float m_d5c0;                                       // 0xd5c0
    float m_d5c4;                                       // 0xd5c4
    float m_d5c8;                                       // 0xd5c8
    float m_d5cc;                                       // 0xd5cc
    char pad_d5d0[0xd6a8 - 0xd5d0];                     // 0xd5d0
    _D3DMULTISAMPLE_TYPE m_d6a8;                        // 0xd6a8
    bool m_d6ac;                                        // 0xd6ac
    char pad_d6ad[0xd6b8 - 0xd6ad];                     // 0xd6ad
    rglTexture *m_d6b8;                                 // 0xd6b8 current color target
    rglTexture *m_d6c0;                                 // 0xd6c0 current depth target
    int m_d6c8;                                         // 0xd6c8 current target mode
};

extern rglRenderer rgl_renderer;

#endif
