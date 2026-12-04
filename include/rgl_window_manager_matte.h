// rglWindow_manager::build_matte_mesh body.
//
// Weak/inline like the rest of the window manager, but split into its own
// header because it needs rglResource_manager, and rgl_window_manager.h is
// included from contexts (the free/ standalone units via game_screen.h) that
// must not pull in rgl_gl_common.h.

#ifndef WBRE_RGL_WINDOW_MANAGER_MATTE_H
#define WBRE_RGL_WINDOW_MANAGER_MATTE_H

#include "rgl_window_manager.h"
#include "../src/rgl/rgl_resource_manager.h"

inline void rglWindow_manager::build_matte_mesh()
{
    m_matte_mesh.clear();
    {
        unsigned int color = 0xa0ffffff;
        rglVec2 size;
        rglVec2 uv0;
        rglVec2 uv1;
        uv1.x = 0.1f;
        uv1.y = 1.0f;
        uv0.x = 0.0f;
        uv0.y = 0.0f;
        size.x = 0.1f;
        size.y = 1.0f;
        rglVec3 base;
        base.x = 0.0f;
        base.y = 0.0f;
        base.z = 0.0f;
        m_matte_mesh.add_rectangle(base, size, uv0, uv1, color);
        m_matte_mesh.compute_corner_normals();
    }
    {
        rglString mesh_name_a("frame_corner_a");
        m_matte_corners[0] = rgl_rm.get_mesh(mesh_name_a)->create_copy();
    }
    {
        rglVec3 scale;
        scale.x = 1.3f;
        scale.y = 1.3f;
        scale.z = 1.0f;
        m_matte_corners[0]->scale_vertices(scale, false, 1.0f);
        m_matte_corners[0]->compute_corner_normals();
        m_matte_corners[0]->recompute_bounding_box();
    }
    {
        rglString mesh_name_b("frame_corner_b");
        m_matte_corners[1] = rgl_rm.get_mesh(mesh_name_b)->create_copy();
    }
    {
        rglVec3 scale;
        scale.x = 1.3f;
        scale.y = 1.3f;
        scale.z = 1.0f;
        m_matte_corners[1]->scale_vertices(scale, false, 1.0f);
        m_matte_corners[1]->compute_corner_normals();
        m_matte_corners[1]->recompute_bounding_box();
    }
    {
        rglString mesh_name_c("frame_corner_c");
        m_matte_corners[2] = rgl_rm.get_mesh(mesh_name_c)->create_copy();
    }
    {
        rglVec3 scale;
        scale.x = 1.3f;
        scale.y = 1.3f;
        scale.z = 1.0f;
        m_matte_corners[2]->scale_vertices(scale, false, 1.0f);
        m_matte_corners[2]->compute_corner_normals();
        m_matte_corners[2]->recompute_bounding_box();
    }
    {
        rglString mesh_name_d("frame_corner_d");
        m_matte_corners[3] = rgl_rm.get_mesh(mesh_name_d)->create_copy();
    }
    {
        rglVec3 scale;
        scale.x = 1.3f;
        scale.y = 1.3f;
        scale.z = 1.0f;
        m_matte_corners[3]->scale_vertices(scale, false, 1.0f);
        m_matte_corners[3]->compute_corner_normals();
        m_matte_corners[3]->recompute_bounding_box();
    }
}

#endif