// rglMesh's rectangle primitives. The vertex/corner builders they call are
// declared in rgl_entity.h and defined (inline) in rgl_mesh_add.h, which this
// header deliberately does not include: the original keeps those calls out of
// line.

#ifndef WBRE_RGL_MESH_RECT_H
#define WBRE_RGL_MESH_RECT_H

#include "rgl_entity.h"

// WBRE_EQUIV _ZN7rglMesh8add_rectERK7rglVec3S2_RK7rglVec2S5_RKj: same four add_vertex/add_face_corner calls, the same two guarded face appends and the same flag writes; GCC 5.4 hoists the {0,0,1} normal and the zero flag above the vertex builds, lays the uv temporaries in different slots and inlines vector<rglMesh_face>::resize - same memory effects.
// WBRE_EQUIV _ZN7rglMesh13add_rectangleERK7rglVec3RK7rglVec2S5_S5_RKj: same four add_vertex/add_face_corner calls, the same two guarded face appends and the same flag writes; GCC 5.4 hoists the {0,0,1} normal and the zero flag above the vertex builds, lays the uv temporaries in different slots and inlines vector<rglMesh_face>::resize - same memory effects.
// A rectangle over the corner positions a/b (the mesh's own vertices are the
// four corners of the a-b box at a.z) with the uv rectangle spanned by
// uv0/uv1; the corners' normal is +z. Each rectangle is two faces.
inline void rglMesh::add_rect(const rglVec3 &a, const rglVec3 &b, const rglVec2 &uv0, const rglVec2 &uv1,
                              const unsigned int &color)
{
    rglTrueVec3 n;
    n.x = 0.0f;
    n.y = 0.0f;
    n.z = 1.0f;
    const unsigned int flag = 0;

    int v0 = add_vertex(rglTrueVec3({a.x, a.y, a.z}));
    int v1 = add_vertex(rglTrueVec3({b.x, a.y, a.z}));
    int v2 = add_vertex(rglTrueVec3({b.x, b.y, a.z}));
    int v3 = add_vertex(rglTrueVec3({a.x, b.y, a.z}));

    int c0 = add_face_corner(v0, uv0, color, n, flag);
    int c1 = add_face_corner(v1, rglVec2({uv1.x, uv0.y}), color, n, flag);
    int c2 = add_face_corner(v2, uv1, color, n, flag);
    int c3 = add_face_corner(v3, rglVec2({uv0.x, uv1.y}), color, n, flag);

    if (!has_own_vertices)
    {
        deform_weights = base_mesh->deform_weights;
        has_own_vertices = true;
    }

    int f0 = (int)deform_weights.size();
    deform_weights.resize(f0 + 1);
    deform_weights[f0].a = (unsigned short)c0;
    deform_weights[f0].b = (unsigned short)c1;
    deform_weights[f0].c = (unsigned short)c2;

    if (!has_own_vertices)
    {
        deform_weights = base_mesh->deform_weights;
        has_own_vertices = true;
    }

    int f1 = (int)deform_weights.size();
    deform_weights.resize(f1 + 1);
    deform_weights[f1].a = (unsigned short)c0;
    deform_weights[f1].b = (unsigned short)c2;
    deform_weights[f1].c = (unsigned short)c3;

    f_2cc = true;
    f_2ec = true;
}

// A rectangle with its lower corner at `base`, `size` wide/tall and spanning
// the uv rectangle uv0 +/- uv1; the corners' normal is +z. Two faces.
inline void rglMesh::add_rectangle(const rglVec3 &base, const rglVec2 &size, const rglVec2 &uv0,
                                   const rglVec2 &uv1, const unsigned int &color)
{
    rglTrueVec3 n;
    n.x = 0.0f;
    n.y = 0.0f;
    n.z = 1.0f;
    const unsigned int flag = 0;

    int v0 = add_vertex(rglTrueVec3({base.x, base.y, base.z}));
    int v1 = add_vertex(rglTrueVec3({base.x + size.x, base.y, base.z}));
    int v2 = add_vertex(rglTrueVec3({base.x + size.x, base.y + size.y, base.z}));
    int v3 = add_vertex(rglTrueVec3({base.x, base.y + size.y, base.z}));

    int c0 = add_face_corner(v0, rglVec2({uv0.x, uv0.y - uv1.y}), color, n, flag);
    int c1 = add_face_corner(v1, rglVec2({uv0.x + uv1.x, uv0.y - uv1.y}), color, n, flag);
    int c2 = add_face_corner(v2, rglVec2({uv0.x + uv1.x, uv0.y}), color, n, flag);
    int c3 = add_face_corner(v3, uv0, color, n, flag);

    if (!has_own_vertices)
    {
        deform_weights = base_mesh->deform_weights;
        has_own_vertices = true;
    }

    int f0 = (int)deform_weights.size();
    deform_weights.resize(f0 + 1);
    deform_weights[f0].a = (unsigned short)c0;
    deform_weights[f0].b = (unsigned short)c1;
    deform_weights[f0].c = (unsigned short)c2;

    if (!has_own_vertices)
    {
        deform_weights = base_mesh->deform_weights;
        has_own_vertices = true;
    }

    int f1 = (int)deform_weights.size();
    deform_weights.resize(f1 + 1);
    deform_weights[f1].a = (unsigned short)c0;
    deform_weights[f1].b = (unsigned short)c2;
    deform_weights[f1].c = (unsigned short)c3;

    f_2cc = true;
    f_2ec = true;
}

#endif
