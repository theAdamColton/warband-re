// rgl renderer: render queue helpers.

#ifndef WBRE_RGL_RENDER_H
#define WBRE_RGL_RENDER_H

#include "rgl_entity.h"

struct rglRender_rec
{
    char pad_0[0x938];
    rglMesh::rglRender_rec_copy_data *copy; // 0x938
    rglMesh *mesh;                          // 0x940
};

// Sort predicate for the render queue (inline: weak in the original).
inline bool rgl_compare_meshes_to_render(const rglRender_rec *a, const rglRender_rec *b)
{
    return a->mesh->sorting_key < b->mesh->sorting_key;
}

#endif
