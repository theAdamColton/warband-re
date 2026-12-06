// Reconstructed rglRender_context member functions.

#include "rgl_render_context.h"

#include "../../include/game.h"
#include "rgl_gl_common.h"
#include "rgl_scene.h"
#include "rgl_shadowmap.h"

extern int rgl_HLSL_mode;
extern float rgl_dt[5];
extern rglShadowmap rgl_shadow_map;

namespace
{
// The scene mesh-list header the context reads at m_at_0x250.
struct rglMesh_list_state
{
    char pad_0[0x0c];
    unsigned int m_at_0xc;   // packed clear/frame colour
    unsigned char m_at_0x10; // list active flag
    char pad_11[0x0f];
    unsigned int m_at_0x20; // packed colour
    float m_at_0x24;        // depth / clip value
};

// 16-byte frame colour {r, g, b, a} normalised to 0..1.
struct rglFrame_color
{
    float r;
    float g;
    float b;
    float a;
};

// Lazy 0x40-byte destination buffer copy (the target keeps this out of line).
void store_frame_color(void **dst, const rglFrame_color &src)
{
    if (!*dst)
        *dst = new char[0x40];
    *reinterpret_cast<rglFrame_color *>(*dst) = src;
}
} // namespace

// WBRE_EQUIV _ZN17rglRender_context21update_sun_visibilityEv: identical light/sun-dir, shadow-projection u/v/w, weight-tap and lerp/clamp logic; differs only in block layout (shadow block inline vs out-of-line), register allocation (acc in xmm1 vs xmm0) and compare polarity (skip-taken inverted) [demoted seed=0x20e6b81897fd426a: run #173 (m1:0x3e0a6286=0): memory write differs at 0x30000292: target=0000000000400000 vs ours=803f000000400000]
// Queue the on-demand textures of every mesh drawn this frame, returning how
// many were queued. With `b` set only a material's first texture slot is
// considered (and only for materials whose flags carry 0x3000); with `b` clear
// all five slots of every material are considered.
// WBRE_EQUIV _ZN17rglRender_context24pre_process_for_texturesERKb: identical walks (same on-demand gate, same 0x3000 material test, same five-slot loop, same count); GCC 5.4 keeps the slot-array base and index in different registers, hoists the empty-count test and rotates the outer loop, so the code is 300 bytes against the original's 291
int rglRender_context::pre_process_for_textures(bool const &b)
{
    int count = 0;
    if (rgl_config.use_ondemand_textures())
    {
        for (size_t i = 0; (size_t)(m_at_0x260 - m_at_0x258) > i; i++)
        {
            rglMesh *mesh = ((rglMesh_render_slot *)m_at_0x258[i])->m_mesh;
            rglMaterial *material = mesh->material;
            if (b)
            {
                if (material->flags & 0x3000)
                {
                    rglTexture *t = material->textures[0];
                    if (t && (t->m_flags & 0x10000000) && t->m_type == 0)
                    {
                        t->add_to_load_queue();
                        count++;
                    }
                }
            }
            else
            {
                for (int j = 0; j < 5; j++)
                {
                    rglTexture *t = material->textures[j];
                    if (t && (t->m_flags & 0x10000000) && t->m_type == 0)
                    {
                        count++;
                        t->add_to_load_queue();
                    }
                }
            }
        }
    }
    return count;
}

void rglRender_context::update_sun_visibility()
{
    rglVec3 pos = m_camera_pos;

    rglVec3 sun_dir;
    if (num_lights() == 0)
    {
        sun_dir.x = 0.0f;
        sun_dir.y = 1.0f;
        sun_dir.z = 0.0f;
    }
    else
    {
        rglLight *light = *(rglLight **)m_at_0x228;
        sun_dir.x = light->m_direction.x;
        sun_dir.y = light->m_direction.y;
        sun_dir.z = light->m_direction.z;
    }

    float buf[10];
    buf[0] = 1.0f;
    buf[1] = 0.9f;
    buf[2] = 0.9f;
    buf[3] = 0.9f;
    buf[4] = 0.9f;
    buf[5] = 0.7f;
    buf[6] = 0.7f;
    buf[7] = 0.7f;
    buf[8] = 0.7f;

    float result;
    if (rgl_shadow_map.m_scene && rgl_HLSL_mode && rgl_shadow_map.m_at_0x10)
    {
        rglScene *scene = rgl_shadow_map.m_scene;
        float dx = pos.x - scene->m_shadow_o.x;
        float dy = pos.y - scene->m_shadow_o.y;
        float dz = pos.z - scene->m_shadow_o.z;
        float u = scene->m_shadow_s.x * dx + scene->m_shadow_s.y * dy + scene->m_shadow_s.z * dz;
        float v = scene->m_shadow_t.x * dx + scene->m_shadow_t.y * dy + scene->m_shadow_t.z * dz;
        float w = scene->m_shadow_b.x * dx + scene->m_shadow_b.y * dy + scene->m_shadow_b.z * dz;
        if (scene->m_shadow_ortho == 0)
        {
            u = (u - scene->m_shadow_u0) / (scene->m_shadow_u1 - scene->m_shadow_u0);
            v = (v - scene->m_shadow_v1) / (scene->m_shadow_v0 - scene->m_shadow_v1);
            w = (-w - scene->m_shadow_w0) / (scene->m_shadow_w1 - scene->m_shadow_w0);
        }
        float target;
        if (u >= 0.0f && u < 1.0f && v >= 0.0f && v < 1.0f)
        {
            float acc = 0.0f;
            float depth = w - 0.001f;
            for (int i = 0; i < 9; i++)
                if (!(depth > 0.0f))
                    acc += buf[i];
            float scaled = acc * 0.13513514f;
            target = scaled + scaled;
        }
        else
        {
            target = 2.0f;
        }
        result = m_sun_visibility + (target - m_sun_visibility) * 10.0f * rgl_dt[2];
    }
    else if (m_at_0x270)
    {
        rglVec3 *target = reinterpret_cast<rglVec3 *>(buf);
        target->x = pos.x - sun_dir.x * 500.0f;
        target->y = pos.y - sun_dir.y * 500.0f;
        target->z = pos.z - sun_dir.z * 500.0f;
        if (m_at_0x270->check_point_can_see_point(pos, *target, 500.0f, 0))
            result = 3.5f * rgl_dt[2] + m_sun_visibility;
        else
            result = m_sun_visibility - rgl_dt[2] * 3.5f;
    }
    else
    {
        result = m_sun_visibility + (2.0f - m_sun_visibility) * 10.0f * rgl_dt[2];
    }

    if (result < 0.0f)
        result = 0.0f;
    else if (result > 1.0f)
        result = 1.0f;
    m_sun_visibility = result;
}

// WBRE_EQUIV _ZN17rglRender_context28set_as_active_render_contextEv: fails fuzz --runs 1500 --seed 0xdaa66d2c7ddf743f (run #522): call #2 before fault differs: target=glDepthMask(('; was EQUIV: identical viewport/clear/projection/save-restore/colour-buffer logic; differs only in block reordering (GCC merged the duplicated clear checks), frame layout (0x68 vs 0x50, rbp vs r12) and the store_frame_color helper being inlined
void rglRender_context::set_as_active_render_context()
{
    bool postfx = m_at_0x60 != 0 && (rgl_DOF_mode_selected || rgl_HDR_mode_selected);
    if (!postfx)
    {
        if (m_at_0x241)
            glViewport(m_at_0x9c, m_at_0xb4 - (m_at_0xa0 + m_at_0xa8), m_at_0xa4, m_at_0xa8);
        else
            glViewport(m_viewport_x, m_at_0x98 - (m_viewport_y + m_viewport_h), m_viewport_w, m_viewport_h);
    }

    if (m_at_0x21c & 0x100)
    {
        unsigned int color = m_at_0x220;
        glClearColor(((color >> 16) & 0xff) / 255.0f, ((color >> 8) & 0xff) / 255.0f, (color & 0xff) / 255.0f,
                     (color >> 24) / 255.0f);
        if (m_at_0x21c & 0x200)
        {
            glDepthMask(1);
            glClear(0x4100);
        }
        else
        {
            glClear(0x4000);
        }
        if (rgl_gc.m_at_0x270 && rgl_gc.m_at_0x270->m_depth_mask == 0)
            glDepthMask(0);
    }
    else if (m_at_0x21c & 0x200)
    {
        glDepthMask(1);
        glClear(0x100);
    }

    if (!postfx && m_at_0x241)
        glViewport(m_viewport_x, m_at_0x98 - (m_viewport_y + m_viewport_h), m_viewport_w, m_viewport_h);

    rglCamera &camera = *reinterpret_cast<rglCamera *>(reinterpret_cast<char *>(this) + 0xb8);
    camera.get_projection_matrix();

    rgl_gc.m_at_0x78 = (m_at_0x1e8 != 0) == (camera.left_handed != 0) ? 2 : 3;

    void *mesh_ptr = m_at_0x250;
    bool proceed = false;
    if (mesh_ptr)
    {
        rglMesh_list_state *st = reinterpret_cast<rglMesh_list_state *>(mesh_ptr);
        if (st->m_at_0x10)
        {
            if (!rgl_gc.m_at_0x05)
            {
                rgl_gc.m_at_0x05 = 1;
                rgl_gc.m_at_0x590 = *reinterpret_cast<float *>(&rgl_gc.m_at_0xf8);
            }
            proceed = true;
        }
        else if (rgl_gc.m_at_0x05)
        {
            rgl_gc.m_at_0x05 = 0;
            *reinterpret_cast<float *>(&rgl_gc.m_at_0xf8) = rgl_gc.m_at_0x590;
            rgl_gc.m_at_0x590 = 0.0f;
            if (st->m_at_0x10)
                proceed = true;
        }
    }
    else if (rgl_gc.m_at_0x05)
    {
        rgl_gc.m_at_0x05 = 0;
        *reinterpret_cast<float *>(&rgl_gc.m_at_0xf8) = rgl_gc.m_at_0x590;
        rgl_gc.m_at_0x590 = 0.0f;
    }
    if (!proceed)
        return;

    rglMesh_list_state *st = reinterpret_cast<rglMesh_list_state *>(mesh_ptr);
    bool cond = st->m_at_0x24 > m_camera_pos.z;
    if (m_at_0x1e9)
        cond = !cond;
    if (cond && cur_game && cur_game->m_19634 == 0)
    {
        unsigned int color = st->m_at_0x20;
        rglFrame_color c;
        c.r = ((color >> 16) & 0xff) / 255.0f;
        c.g = ((color >> 8) & 0xff) / 255.0f;
        c.b = (color & 0xff) / 255.0f;
        c.a = (color >> 24) / 255.0f;
        store_frame_color(&rgl_gc.m_at_0x558, c);
    }
    else
    {
        unsigned int color = st->m_at_0xc;
        rglFrame_color c;
        c.r = ((color >> 16) & 0xff) / 255.0f;
        c.g = ((color >> 8) & 0xff) / 255.0f;
        c.b = (color & 0xff) / 255.0f;
        c.a = (color >> 24) / 255.0f;
        if (!rgl_gc.m_at_0x558)
            rgl_gc.m_at_0x558 = new char[0x40];
        *reinterpret_cast<rglFrame_color *>(rgl_gc.m_at_0x558) = c;
    }
}

rglRender_context::~rglRender_context()
{
    cleanup();
    if (m_at_0x278)
        ::operator delete(m_at_0x278);
    if (m_at_0x258)
        ::operator delete(m_at_0x258);
    if (m_at_0x228)
        ::operator delete(m_at_0x228);
    if (m_at_0x20)
        ::operator delete(m_at_0x20);
}
