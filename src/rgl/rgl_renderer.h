// rglRenderer: the main renderer class with postFX support.

#ifndef WBRE_RGL_RENDERER_H
#define WBRE_RGL_RENDERER_H

#include "rgl_resource_manager.h"
#include "rgl_string.h"

class rglRender_context;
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

    char pad_0[0xd6ac]; // 0x00
    bool m_d6ac;        // 0xd6ac
};

extern rglRenderer rgl_renderer;

#endif
