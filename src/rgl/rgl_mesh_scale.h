// rglMesh::scale_vertices(float) body.
//
// Inline (the original's binding is weak), like the other mesh helpers kept in
// their own headers (rgl_mesh_ctor.h, rgl_mesh_copy.h, rgl_mesh_bounds.h).

#ifndef WBRE_RGL_MESH_SCALE_H
#define WBRE_RGL_MESH_SCALE_H

#include <vector>

#include "rgl_entity.h"

// One entry of the mesh's deform buffer: the range of scaled positions that
// belong to it, then padding (the record is 0x30 bytes).
struct rglMesh_deform_rec
{
    float *first;      // 0x00
    float *last;       // 0x08
    char pad_10[0x20]; // 0x10
}; // 0x30

// Verified 2024: the equiv harness maps only the target function's own pages, so its call into the
// unnamed 945B ensure_local helper (0xe0d230 / 0xecdf90, two static copies) always traps and has no
// effect, while any body we provide executes (and the runner then even steps into the vector
// operator= targets it calls) -- the two can therefore only ever MATCH byte-for-byte, never be
// verified as EQUIV, until that helper is reconstructed and its own copies matched.
// WBRE_WIP _ZN7rglMesh14scale_verticesEf: the vertex loop matches the target instruction for instruction, but the leading ensure_local() call has no reconstructable body yet (the 945B static deform-copy helper is unnamed in the target) so the equiv runner cannot resolve the relocation; the deform-record loop also differs (GCC 5.4 turns the unsigned do-while into a counted loop, 514 vs 512 bytes).
// Multiplies every vertex position, every deform position and the bounding
// volume by `factor`. Meshes sharing their data with a base mesh first take
// their own copy of it.
inline void rglMesh::scale_vertices(float factor)
{
    if (!has_own_faces)
        ensure_local();

    std::vector<rglMesh_vertex> const &verts = mesh_vertices;
    size_t count = verts.size();
    if (count != 0)
    {
        unsigned int i = 0;
        do
        {
            rglMesh_vertex &v = const_cast<rglMesh_vertex &>(verts[i]);
            v.a.x *= factor;
            v.a.y *= factor;
            v.a.z *= factor;
            v.b.x *= factor;
            v.b.y *= factor;
            v.b.z *= factor;
            i++;
        } while (i < count);
    }

    unsigned int recs = (unsigned int)deform.count;
    if (recs != 0)
    {
        rglMesh_deform_rec const *table = (rglMesh_deform_rec const *)deform.handle;
        unsigned int i = 0;
        do
        {
            float *first = table[i].first;
            float *last = table[i].last;
            if (first != last)
            {
                do
                {
                    first[0] *= factor;
                    first[1] *= factor;
                    first[2] *= factor;
                    first += 3;
                } while (first != last);
            }
            i++;
        } while (i < recs);
    }

    f_394.a.x *= factor;
    f_394.a.y *= factor;
    f_394.a.z *= factor;
    f_394.b.x *= factor;
    f_394.b.y *= factor;
    f_394.b.z *= factor;
    f_394.c.x *= factor;
    f_394.c.y *= factor;
    f_394.c.z *= factor;
    f_394.r *= factor;
    f_2cc = true;
}

#endif