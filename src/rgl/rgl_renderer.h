// rglRenderer: the main renderer class with postFX support.

#ifndef WBRE_RGL_RENDERER_H
#define WBRE_RGL_RENDERER_H

#include "rgl_resource_manager.h"
#include "rgl_string.h"
#include "rgl_render_context.h"

#include <vector>

class rglTexture;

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
    void draw_fullscreen_quad();
    void draw_postFX_node(const rglRender_context *ctx, rglRender_postFX_Node *node);
    void restore_resources();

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
    char pad_cac8[0xd6ac - 0xcac8];                     // 0xcac8
    bool m_d6ac;                                        // 0xd6ac
};

extern rglRenderer rgl_renderer;

#endif
