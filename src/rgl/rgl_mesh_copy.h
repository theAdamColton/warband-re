// rglMesh::create_copy, inline; it calls the constructor out of line
// (see rgl_mesh_ctor.h, deliberately not included here).

#ifndef WBRE_RGL_MESH_COPY_H
#define WBRE_RGL_MESH_COPY_H

#include "rgl_entity.h"

// A new mesh sharing this one's base data, material and render settings.
inline rglMesh *rglMesh::create_copy()
{
    rglMesh *m = new rglMesh;
    if (base_mesh)
        m->set_base_mesh(base_mesh);
    else
        m->set_base_mesh(this);
    m->material = material;
    if (material)
        material->f_1a0++;
    m->has_own_vertices = false;
    m->has_own_faces = false;
    m->f_158 = f_158;
    m->color = color;
    m->f_168 = f_168;
    m->m_name = m_name;
    m->is_shared = false;
    m->f_390 = f_390;
    m->f_394 = f_394;
    m->f_170 = f_170;
    m->f_174 = f_174;
    m->render_flags = render_flags;
    m->f_278 = f_278;
    return m;
}

// A new mesh sharing this one's base data and material but resetting the
// render-state fields; unlike create_copy it keeps no copy of the bounding
// volume or render flags.
inline rglMesh *rglMesh::create_reference_copy()
{
    rglMesh *m = new rglMesh;
    if (base_mesh)
        m->set_base_mesh(base_mesh);
    else
        m->set_base_mesh(this);
    m->material = material;
    if (material)
        material->f_1a0++;
    m->has_own_vertices = false;
    m->has_own_faces = false;
    m->f_158 = f_158;
    m->color = color;
    m->f_168 = f_168;
    m->m_name = m_name;
    m->f_390 = f_390;
    return m;
}

#endif
