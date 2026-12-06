// rglMesh::translate_vertices(rglTrueVec3 const&) body.
//
// Inline (the original's binding is weak), kept in its own header like
// rgl_mesh_add.h / rgl_mesh_scale.h.

#ifndef WBRE_RGL_MESH_TRANSLATE_H
#define WBRE_RGL_MESH_TRANSLATE_H

#include <cstddef>
#include <vector>

#include "rgl_entity.h"

// The target calls these vector members out of line (weak symbols at
// 0xde0610/0xde08c0/0xde0aa0/0xde43d0 and vector<rglTrueVec3>::
// _M_default_append at 0xde0df0); the extern template declarations keep
// GCC 5.4 from inlining them here.
extern template class std::vector<rglCorner>;
extern template class std::vector<rglCorner_skin_data>;
extern template class std::vector<rglMesh_vertex>;
extern template class std::vector<rglVertex_group>;
extern template class std::vector<rglTrueVec3>;

// One deform record (0x30 bytes) of the mesh's local position data: two
// vectors of positions, accessed through the raw view below when the
// records are destroyed or zeroed (the target inlines those).
struct rglMesh_deform_rec_pos
{
    std::vector<rglTrueVec3> f_0;  // 0x00 positions
    std::vector<rglTrueVec3> f_18; // 0x18 positions
}; // 0x30

struct rglMesh_deform_rec_raw
{
    void *f_0; // 0x00 the first vector's buffer
    char pad_8[0x10];
    void *f_18; // 0x18 the second vector's buffer
    char pad_20[0x10];
}; // 0x30

// Copies one record position vector: grows `dst` to `src`'s size (out of
// line _M_default_append in the target) and copies the elements.
static inline void rgl_mesh_copy_pos_vec(std::vector<rglTrueVec3> const &src, std::vector<rglTrueVec3> &dst)
{
    size_t n = src.size();
    if (n > dst.size())
        dst.resize(n);
    for (size_t i = 0; i < n; i++)
        dst[i] = src[i];
}

// Translates every position of the mesh: the vertex positions, the local
// deform records' first position vector and the bounding volume. Meshes
// without their own face data first copy it (and the deform records) from
// the base mesh.
// WBRE_EQUIV _ZN7rglMesh18translate_verticesERK11rglTrueVec3: identical ensure-local copy (four vector operator=, deform.data delete[], record-block destroy with per-buffer operator delete, fresh block with count header, zeroed records, per-record vector resize+copy, memcpy), same vertex/record/bounds translation and flags; only codegen differs -- the vector members stay out-of-line calls (extern template) while the target's inlined ~vector zero/destroy loops and the counted vs pointer-induction translate loops differ in layout (see gate diff)
inline void rglMesh::translate_vertices(const rglTrueVec3 &v)
{
    if (!has_own_faces)
    {
        face_corners = base_mesh->face_corners;
        corner_skin = base_mesh->corner_skin;
        mesh_vertices = base_mesh->mesh_vertices;
        vertex_groups = base_mesh->vertex_groups;

        int count = base_mesh->deform.count;
        deform.count = count;

        if (deform.data)
        {
            delete[] deform.data;
            deform.data = 0;
        }

        if (deform.handle)
        {
            char *block = (char *)deform.handle - 8;
            size_t recs = *(size_t *)block;
            rglMesh_deform_rec_raw *records = (rglMesh_deform_rec_raw *)deform.handle;
            rglMesh_deform_rec_raw *it = records + recs;
            while (it != records)
            {
                --it;
                if (it->f_18)
                    ::operator delete(it->f_18);
                if (it->f_0)
                    ::operator delete(it->f_0);
            }
            delete[] block;
            deform.handle = 0;
        }

        if (count > 0)
        {
            deform.data = new int[count];

            char *block = new char[sizeof(rglMesh_deform_rec_pos) * (size_t)count + 8];
            *(size_t *)block = (size_t)count;
            size_t *zero = (size_t *)(block + 8);
            for (size_t i = 0; i < (size_t)count * 6; i++)
                zero[i] = 0;
            rglMesh_deform_rec_pos *records = (rglMesh_deform_rec_pos *)(block + 8);
            deform.handle = records;

            rglMesh_deform_rec_pos const *src_records =
                (rglMesh_deform_rec_pos const *)base_mesh->deform.handle;
            for (int i = 0; i < count; i++)
            {
                rgl_mesh_copy_pos_vec(src_records[i].f_0, records[i].f_0);
                rgl_mesh_copy_pos_vec(src_records[i].f_18, records[i].f_18);
            }

            memcpy(deform.data, base_mesh->deform.data, (size_t)count * sizeof(int));
        }

        has_own_faces = true;
    }

    size_t nverts = mesh_vertices.size();
    if (nverts != 0)
    {
        for (size_t i = 0; i < nverts; i++)
        {
            rglMesh_vertex &w = mesh_vertices[i];
            w.a.x += v.x;
            w.a.y += v.y;
            w.a.z += v.z;
            w.b.x += v.x;
            w.b.y += v.y;
            w.b.z += v.z;
        }
    }

    int count = deform.count;
    if (count > 0)
    {
        rglMesh_deform_rec_pos *records = (rglMesh_deform_rec_pos *)deform.handle;
        for (int i = 0; i < count; i++)
        {
            std::vector<rglTrueVec3> &positions = records[i].f_0;
            size_t n = positions.size();
            if (n != 0)
            {
                for (size_t j = 0; j < n; j++)
                {
                    positions[j].x += v.x;
                    positions[j].y += v.y;
                    positions[j].z += v.z;
                }
            }
        }
    }

    f_2cc = true;

    f_394.a.x += v.x;
    f_394.a.y += v.y;
    f_394.a.z += v.z;
    f_394.b.x += v.x;
    f_394.b.y += v.y;
    f_394.b.z += v.z;
    f_394.c.x += v.x;
    f_394.c.y += v.y;
    f_394.c.z += v.z;
}

#endif