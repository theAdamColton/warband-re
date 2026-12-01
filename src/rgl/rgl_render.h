// rgl renderer: render queue helpers.

#ifndef WBRE_RGL_RENDER_H
#define WBRE_RGL_RENDER_H

struct rglMesh
{
    char pad_0[0x380];
    unsigned long sort_key; // 0x380 (material/shader key?)
};

struct rglRender_rec
{
    char pad_0[0x940];
    rglMesh *mesh; // 0x940
};

// Sort predicate for the render queue (inline: weak in the original).
inline bool rgl_compare_meshes_to_render(const rglRender_rec *a, const rglRender_rec *b)
{
    return a->mesh->sort_key < b->mesh->sort_key;
}

#endif
