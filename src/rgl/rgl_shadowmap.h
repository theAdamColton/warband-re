// Reconstructed rglShadowmap: a render-context owner that embeds an
// rglRender_context at offset 0x20 (a 0x20-byte prefix holds the shadow
// material / depth surface and the shadow map size) plus a back-reference to
// its scene at 0x340. The destructor marks the embedded context's m_flag so its
// cleanup() is a no-op, then lets the embedded context's destructor run
// (tail-called, adjusting this by 0x20). Defined inline (weak) to match the
// target's weak binding.

#ifndef WBRE_RGL_SHADOWMAP_H
#define WBRE_RGL_SHADOWMAP_H

#include "../../include/basic_game.h"
#include "rgl_entity.h"
#include "rgl_gl_common.h"
#include "rgl_render_context.h"
#include "rgl_renderer.h"
#include "rgl_resource_manager.h"
#include "rgl_scene.h"

class rglScene;

class rglShadowmap
{
    friend class rglRender_context;

  public:
    inline ~rglShadowmap()
    {
        m_rc.m_flag = 1;
    }

    // (Re)initialise the shadow map for scene: derive the shadow frame from the
    // scene lights, reset the scene bounds, and drop the render-target resources
    // when the configured shadow-map quality changed.
    // WBRE_WIP _ZN12rglShadowmap4initEP8rglScene: fails gate --seed 0x3c6ef372fe94f82a (run #69): memory write differs at 0x30100323: target=7fffffff7fffffff vs ours=ffffffff7fffffff; was EQUIV: same bounds/light accumulation/frame build and quality-change cleanup; only SSE register allocation, loop block layout, sqrt fallback placement and w-component elision differ
    inline void init(rglScene *scene)
    {
        m_scene = scene;

        scene->bb_min.x = 10000.0f;
        scene->bb_min.y = 10000.0f;
        scene->bb_min.z = 10000.0f;
        scene->bb_max.x = -10000.0f;
        scene->bb_max.y = -10000.0f;
        scene->bb_max.z = -10000.0f;
        scene->bb_size.x = 1.0f;
        scene->bb_size.y = 1.0f;
        scene->bb_size.z = 1.0f;
        scene->bb_center.x = 0.0f;
        scene->bb_center.y = 0.0f;
        scene->bb_center.z = 0.0f;
        scene->bb_center_parent.x = 0.0f;
        scene->bb_center_parent.y = 0.0f;
        scene->bb_center_parent.z = 0.0f;
        scene->m_at_0x3a0.x = 0.0f;
        scene->m_at_0x3a0.y = 0.0f;
        scene->m_at_0x3a0.z = 0.0f;

        rglVec3 dir;
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
        std::vector<rglLight *> &lights = scene->lights();
        for (size_t i = 0; i < lights.size(); i++)
        {
            rglLight *light = lights[i];
            float dx, dy, dz;
            float cr, cg, cb;
            if (light->m_type == 2 && (light->m_flags & 1) == 0)
            {
                dx = light->m_direction.x * 0.33f;
                dy = light->m_direction.y * 0.33f;
                dz = light->m_direction.z * 0.33f;
                cr = light->m_color.x;
                cg = light->m_color.y;
                cb = light->m_color.z;
            }
            else
            {
                dx = 0.0f - light->m_position.x;
                dy = 0.0f - light->m_position.y;
                dz = 0.0f - light->m_position.z;
                float len_sq = dx * dx + dy * dy + dz * dz;
                float len = sqrtf(len_sq);
                if (len > 1.0e-10f)
                {
                    float inv = 1.0f / len;
                    dx = dx * inv * 0.33f;
                    dy = dy * inv * 0.33f;
                    dz = dz * inv * 0.33f;
                }
                else
                {
                    dx = 0.0f;
                    dy = 0.33f;
                    dz = 0.0f;
                }
                float inv_sq = 1.0f / (len * len);
                cr = light->m_color.x * inv_sq;
                cg = light->m_color.y * inv_sq;
                cb = light->m_color.z * inv_sq;
            }

            float sum = cg + cr + cb;
            scene->m_at_0x3a0.x += cr;
            scene->m_at_0x3a0.y += cg;
            scene->m_at_0x3a0.z += cb;
            dir.x += dx * sum;
            dir.y += dy * sum;
            dir.z += dz * sum;
        }

        dir.normalize();
        if (scene->m_at_0x3a0.x > 0.95f)
            scene->m_at_0x3a0.x = 0.95f;
        if (scene->m_at_0x3a0.y > 0.95f)
            scene->m_at_0x3a0.y = 0.95f;
        if (scene->m_at_0x3a0.z > 0.95f)
            scene->m_at_0x3a0.z = 0.95f;

        rglVec3 up;
        up.x = -dir.x;
        up.y = -dir.y;
        up.z = -dir.z;
        if (up.z < 0.1f)
            up.z = 0.1f;

        scene->shadow_frame.rot_f.x = 0.0f;
        scene->shadow_frame.rot_f.y = 0.0f;
        scene->shadow_frame.rot_f.z = 1.0f;
        scene->shadow_frame.rot_u.x = up.x;
        scene->shadow_frame.rot_u.y = up.y;
        scene->shadow_frame.rot_u.z = up.z;
        rglVec3 side = cross(scene->shadow_frame.rot_f, scene->shadow_frame.rot_u);
        scene->shadow_frame.rot_s.x = side.x;
        scene->shadow_frame.rot_s.y = side.y;
        scene->shadow_frame.rot_s.z = side.z;
        scene->shadow_frame.rot_s.normalize();
        rglVec3 forward = cross(scene->shadow_frame.rot_u, scene->shadow_frame.rot_s);
        scene->shadow_frame.rot_f.x = forward.x;
        scene->shadow_frame.rot_f.y = forward.y;
        scene->shadow_frame.rot_f.z = forward.z;
        scene->shadow_frame.rot_f.normalize();
        m_scene->shadow_frame.o.x = 0.0f;
        m_scene->shadow_frame.o.y = 0.0f;
        m_scene->shadow_frame.o.z = 0.0f;

        if (rgl_config.m_at_0x114 != rgl_config.m_at_0x118)
        {
            m_rc.cleanup();
            if (m_depth)
            {
                rgl_rm.return_depth_stencil_surface(m_depth);
                m_depth = 0;
            }
            if (m_material)
            {
                rgl_rm.return_render_target_material(m_material);
                m_material = 0;
            }
            rgl_config.m_at_0x114 = rgl_config.m_at_0x118;
        }
    }

    // Build the shadow render targets and render the scene's shadow passes.
    // Returns whether shadows are active this frame.
    // WBRE_EQUIV _ZN12rglShadowmap18build_shadows_HLSLEv: same reset, render-target creation/restore, quality-retry clamp, four-pass render loop and disable cleanup; GCC lays out the cold retry/disable blocks and register allocation differently
    inline char build_shadows_HLSL()
    {
        m_rc.m_rt_0x38 = 0;
        m_rc.m_rt_0x48 = 0;
        m_rc.m_at_0x240 = 0;
        m_rc.m_at_0x298 = 0;
        m_rc.m_at_0x50 = -1;
        for (size_t i = 0; i < (size_t)(m_rc.mesh_end() - m_rc.mesh_begin()); i++)
            m_rc.mesh_begin()[i]->clear();

        if (rgl_config.m_at_0x30 == 0)
            return 1;

        if (!m_depth)
        {
            m_depth = rgl_rm.get_free_depth_stencil_surface(m_width, m_height, (_D3DFORMAT)0x50,
                                                            D3DMULTISAMPLE_NONE);
            m_rc.m_at_0x220 = -1;
        }

        m_rc.m_at_0x1e8 = 1;

        if (!m_material)
        {
            m_material = rgl_rm.get_free_render_target_material(m_width, m_height, (_D3DFORMAT)0x72, 0);
            if (!m_material)
                return 0;

            m_material->m_at_0xb8 = "shadow_shader";
            m_material->shader = rgl_rm.get_working_shader(m_material->m_at_0xb8);
            m_material->flags = 0x108;
            m_material->textures[0]->restore_Imp();
            m_material->textures[0]->m_flags = 0x300000;
        }

        if (!m_depth)
            return 0;

        if (!m_depth->m_loaded || !m_material->textures[0]->m_loaded)
        {
            while (true)
            {
                rgl_rm.garbage_collect_render_target_textures(true);

                if (!m_depth->m_loaded)
                    m_depth->restore_Imp();
                if (!m_material->textures[0]->m_loaded)
                    m_material->textures[0]->restore_Imp();

                if (m_depth->m_loaded && m_material->textures[0]->m_loaded)
                    break;

                if (rgl_config.m_at_0x114 <= 0)
                    goto disable;

                int level = --rgl_config.m_at_0x114;
                m_width = 0x400;
                m_height = 0x400;
                int limit = 0x400;
                if (level == 1)
                {
                    m_width = 0x800;
                    m_height = 0x800;
                    limit = 0x800;
                }
                else if (level == 2)
                {
                    m_width = 0x1000;
                    m_height = 0x1000;
                    limit = 0x1000;
                }
                else if (level == 3)
                {
                    m_width = 0x2000;
                    m_height = 0x2000;
                    limit = 0x2000;
                }

                int max_w;
                int max_h;
                glGetIntegerv(0xd33, &max_w);
                glGetIntegerv(0xd33, &max_h);
                if (limit > max_w || m_height > max_h)
                {
                    glGetIntegerv(0xd33, &max_w);
                    glGetIntegerv(0xd33, &max_h);
                    m_width = max_w;
                    m_height = max_h;
                }

                rgl_gc.m_shadow_inv_size = 1.0f / (float)m_width;
                rgl_gc.m_shadow_size = (float)m_width;

                FILE *f = basic_game.open_personal_common_file("rgl_config.txt", "w");
                rgl_config.write(f);
                fclose(f);
            }
        }

        {
            float lod_quality = m_scene->lod_quality_scale;
            m_scene->lod_quality_scale = 1000000.0f;

            m_depth->restore_Imp();
            m_material->textures[0]->restore_Imp();

            if (!m_material || !m_depth)
                return 0;
            rglTexture *shadow_texture = m_material->textures[0];
            char result = shadow_texture->m_loaded;
            if (!result)
                return 0;

            m_rc.m_rt_0x38 = shadow_texture;
            m_rc.m_rt_0x48 = m_depth;
            m_rc.m_at_0x248 = 0;
            m_rc.m_at_0x249 = 0;
            for (int i = 0; i < 4; i++)
            {
                m_rc.m_at_0x21c = (i == 0) ? 0x301 : 1;
                m_scene->render_in_passes(&m_rc, i, 4);
                if (rgl_config.use_ondemand_textures())
                {
                    bool b = true;
                    m_rc.pre_process_for_textures(b);
                    rgl_wait_for_all_textures(10);
                }
                if (rgl_renderer.render_all(&m_rc))
                    SDL_GL_SwapWindow(main_window);
            }

            m_scene->lod_quality_scale = lod_quality;
            return result;
        }

    disable:
        rgl_config.m_at_0x30 = 0;
        if (m_material)
        {
            if (m_material->textures[0])
                rgl_rm.return_render_target_texture(m_material->textures[0]);
            rgl_rm.return_render_target_material(m_material);
        }
        if (m_depth)
            rgl_rm.return_render_target_texture(m_depth);

        m_scene->m_at_0x1a0 = 0;
        m_depth = 0;
        m_material = 0;
        m_scene->m_at_0x19c = 0;
        rgl_post_warning_line("Unable to create shadowmap resources, shadows are disabled ");
        return 0;
    }

    // World-space shadow coordinates: center of the scene's bounding box, that
    // center in the shadow frame's parent space, and the box extents.
    // WBRE_EQUIV _ZN12rglShadowmap19setup_shadow_coordsEv: same center/size/frame math (identical values and offsets); differs only in SSE instruction scheduling of the independent z/y loads+muls (target loads min.z into xmm0 first, ours min.y first)
    inline void setup_shadow_coords()
    {
        m_scene->bb_center = (m_scene->bb_min + m_scene->bb_max) * 0.5f;
        m_scene->bb_center_parent = m_scene->shadow_frame.transform_to_parent(m_scene->bb_center);
        m_scene->bb_size = m_scene->bb_max - m_scene->bb_min;
    }

  private:
    rglMaterial *m_material; // 0x00 shadow render-target material
    rglTexture *m_depth;     // 0x08 shadow depth/stencil surface
    int m_at_0x10;           // 0x10 shadow pass enable flag
    int m_width;             // 0x14 shadow map width
    int m_height;            // 0x18 shadow map height
    char pad_1c_[4];         // 0x1c
    rglRender_context m_rc;  // 0x20 (ends at 0x340)
    rglScene *m_scene;       // 0x340
};

#endif
