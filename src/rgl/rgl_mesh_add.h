// rglMesh's builder methods (add_vertex/add_face/add_face_corner/clear),
// inline like the original (weak), kept in their own header like
// rgl_mesh_ctor.h / rgl_mesh_scale.h.

#ifndef WBRE_RGL_MESH_ADD_H
#define WBRE_RGL_MESH_ADD_H

#include "rgl_entity.h"

// Appends `v` as a new vertex (both position slots) and returns its index.
inline int rglMesh::add_vertex(const rglTrueVec3 &v)
{
    if (!has_own_faces)
        ensure_local();

    int n = (int)mesh_vertices.size();
    mesh_vertices.resize(n + 1);
    rglMesh_vertex &w = mesh_vertices[n];
    w.a = v;
    w.b = v;
    return n;
}

// Appends a face over three corner indices; meshes without their own face
// data first copy it from the base mesh.
// WBRE_EQUIV _ZN7rglMesh8add_faceEiii: identical guard/copy/resize/short-store sequence, but GCC 5.4 inlines vector<rglMesh_face>::operator= and resize/_M_default_append here while the target calls them out of line (0xde0c60/0xde1600); same memory effects.
inline void rglMesh::add_face(int a, int b, int c)
{
    if (!has_own_vertices)
    {
        deform_weights = base_mesh->deform_weights;
        has_own_vertices = true;
    }

    int n = (int)deform_weights.size();
    deform_weights.resize(n + 1);
    deform_weights[n].a = (unsigned short)a;
    deform_weights[n].b = (unsigned short)b;
    deform_weights[n].c = (unsigned short)c;
}

// Appends a corner (vertex instance) of a face: position `v` twice, uv, the
// face id and the material/flag words; returns the corner's index.
inline int rglMesh::add_face_corner(int face_id, const rglVec2 &uv, const unsigned int &mat,
                                    const rglTrueVec3 &v, const unsigned int &flag)
{
    if (!has_own_faces)
        ensure_local();

    int n = (int)face_corners.size();
    face_corners.resize(n + 1);
    rglCorner &c = face_corners[n];
    c.s = (short)face_id;
    c.uv = uv;
    c.u0 = mat;
    c.u1 = flag;
    c.v1 = v;
    c.v0 = v;
    return n;
}

// Appends one corner of a triangle: the vertex instance at `vertex`, uv `uv`,
// the material word `color` (flag word clear) and the placeholder normal
// (0, 0, 1) in both position slots; returns the corner's index.
inline int rglMesh::add_triangle_corner(int vertex, const rglVec2 &uv, const unsigned int &color)
{
    if (!has_own_faces)
        ensure_local();

    int n = (int)face_corners.size();
    face_corners.resize(n + 1);
    rglCorner &c = face_corners[n];
    c.s = (short)vertex;
    c.uv = uv;
    c.u0 = color;
    c.u1 = 0;
    c.v1.x = 0.0f;
    c.v1.y = 0.0f;
    c.v1.z = 1.0f;
    c.v0.x = 0.0f;
    c.v0.y = 0.0f;
    c.v0.z = 1.0f;
    return n;
}

// Appends a triangle: three new vertices (a, b, c), one corner per vertex
// (placeholder normal (0, 0, 1)), then a face over the three new corners.
// Meshes without their own face data first copy it from the base mesh; the
// mesh is flagged for a rebuild.
inline void rglMesh::add_triangle(const rglTrueVec3 &a, const rglTrueVec3 &b, const rglTrueVec3 &c,
                                  const rglVec2 &uv0, const rglVec2 &uv1, const rglVec2 &uv2,
                                  const unsigned int &color)
{
    int v0 = add_vertex(a);
    int v1 = add_vertex(b);
    int v2 = add_vertex(c);
    int c0 = add_triangle_corner(v0, uv0, color);
    int c1 = add_triangle_corner(v1, uv1, color);
    int c2 = add_triangle_corner(v2, uv2, color);

    if (!has_own_vertices)
    {
        deform_weights = base_mesh->deform_weights;
        has_own_vertices = true;
    }

    int n = (int)deform_weights.size();
    deform_weights.resize(n + 1);
    deform_weights[n].a = (unsigned short)c0;
    deform_weights[n].b = (unsigned short)c1;
    deform_weights[n].c = (unsigned short)c2;

    f_2cc = true;
    f_2ec = true;
}

// Empties the mesh's dynamic parts (same five resize(0)s Game::set_info_mesh
// runs before rebuilding a text mesh).
// WBRE_EQUIV _ZN7rglMesh5clearEv: identical five resize(0) blocks in the same order; only the vertex_groups loop guard's cmp operand order differs (target cmp r13,r12 / ours cmp r12,r13, both followed by je) - pure codegen.
inline void rglMesh::clear()
{
    corner_skin.resize(0);
    mesh_vertices.resize(0);
    deform_weights.resize(0);
    face_corners.resize(0);
    vertex_groups.resize(0);
}

#endif