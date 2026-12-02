// rglRenderer: the main renderer class with postFX support.

#ifndef WBRE_RGL_RENDERER_H
#define WBRE_RGL_RENDERER_H

class rglRender_context;

struct rglRender_postFX_Node
{
    char pad_0[0xc0];
    int m_at_0xc0; // 0xc0 reference count / frame counter
};

class rglRenderer
{
  public:
    void draw_postFX_node(const rglRender_context *ctx, rglRender_postFX_Node *node);
};

#endif
