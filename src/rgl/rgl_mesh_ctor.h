// rglMesh's constructor, inline but kept out of rgl_entity.h: the original
// never inlines it (all 37 callers call it).

#ifndef WBRE_RGL_MESH_CTOR_H
#define WBRE_RGL_MESH_CTOR_H

#include "rgl_entity.h"

inline rglMesh::rglMesh()
    : face_data_id(-1), f_2c0(-1), f_2c4(0), f_2c8(2), f_2cc(true), f_2d0(0), f_2d4(0), f_2dc(-1), f_2e0(-1),
      vertex_data_id(0), f_2e8(2), f_2ec(true), f_2f0(0), f_2f4(0)
{
    base_mesh = 0;
    has_own_vertices = true;
    has_own_faces = true;
    f_170 = 0;
    material = 0;
    f_158 = 0;
    f_15c = 0;
    f_160 = false;
    color = 0xffffffff;
    f_168 = -1;
    deform_time_a = -1.0f;
    deform_time_b = -1.0f;
    f_278.identity();
    f_33c.identity();
    render_flags = 0xffff;
    f_2fc.identity();
    f_174 = 0;
    f_178.identity();
    f_16c = 0;
    render_order = 0x80;
    f_388 = 0;
    f_390 = 0;
    is_shared = false;
    f_250 = 0;
    sorting_key_valid = false;
    f_234 = -1;
}

#endif
