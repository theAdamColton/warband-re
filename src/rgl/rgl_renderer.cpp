// rglRenderer member functions.

#include "rgl_renderer.h"
#include "rgl_entity.h"
#include "rgl_gl_common.h"
#include "rgl_graphics_context.h"
#include "rgl_opengl_effect.h"
#include "rgl_postfx_params.h"
#include "rgl_texture.h"

#include <ctime>
#include <utility>

extern int rgl_HLSL_mode;
extern bool rgl_DOF_mode_selected;
extern bool rgl_HDR_mode_selected;

// WBRE_EQUIV _ZN11rglRenderer17set_render_targetEP10rglTextureS1_i: identical code, GCC lays out the two cold blocks (early-return vs failedAssert) in the opposite order.
bool rglRenderer::set_render_target(rglTexture *rt, rglTexture *depth, int mode)
{
    if (m_d6b8 == rt)
    {
        if (m_d6c8 == mode)
            return m_d6c0 != depth;
    }

    if (rt && !rt->m_loaded)
    {
        if (!(rt->m_flags & 0x20000000))
        {
            struct timespec ts;
            ts.tv_sec = 0;
            ts.tv_nsec = 10000000;
            nanosleep(&ts, NULL);
        }
        rt->restore_Imp();
        if (!rt->m_loaded)
        {
            rgl_post_warning_line("set_render_target fails: Could not restore render target texture");
            m_cacc = 1;
            rt = NULL;
        }
    }

    if (rt == NULL)
    {
        __glewBindFramebuffer(0x8d40, 0);
        glViewport(0, 0, rgl_window_manager.m_c38, rgl_window_manager.m_client_height);
    }
    else if (rt->m_level == 3)
    {
        failedAssert("/home/taleworlds/Develop/MBExp/rgl/rglRenderer.cpp", 0x135c, "Not implemented yet!");
    }
    else
    {
        __glewBindFramebuffer(0x8d40, rgl_gc.m_at_0x100);
        __glewFramebufferTexture2D(0x8d40, 0x8ce0, 0xde1, rt->get_cur_handle0(), 0);
        __glewFramebufferRenderbuffer(0x8d40, 0x8d00, 0x8d41, rt->m_at_0x108);
        glViewport(0, 0, rt->m_at_0xc0, rt->m_at_0xc4);
    }

    m_d6b8 = rt;
    m_d6c8 = mode;
    return true;
}

void rglRenderer::draw_fullscreen_quad()
{
    glDisable(0xb44);
    __glewBindBuffer(0x8892, rgl_gc.m_at_0x108);
    glDrawArrays(7, 0, 4);
    glEnable(0xb44);
}

void rglRenderer_draw_postFX_node_cold(rglRenderer *self, const rglRender_context *ctx,
                                       rglRender_postFX_Node *node);

void rglRenderer::draw_postFX_node(const rglRender_context *ctx, rglRender_postFX_Node *node)
{
    if (node->m_at_0xc0 > 0)
        node->m_at_0xc0--;
    else
        rglRenderer_draw_postFX_node_cold(this, ctx, node);
}

void rglRenderer::return_postFX_nodes_rt()
{
    if (m_node_cfa0.m_texture)
    {
        rgl_rm.return_render_target_texture(m_node_cfa0.m_texture);
        m_node_cfa0.m_texture = 0;
    }
    if (m_node_cad0.m_texture)
    {
        rgl_rm.return_render_target_texture(m_node_cad0.m_texture);
        m_node_cad0.m_texture = 0;
    }
    if (m_node_cb98.m_texture)
    {
        rgl_rm.return_render_target_texture(m_node_cb98.m_texture);
        m_node_cb98.m_texture = 0;
    }
    if (m_node_cc60.m_texture)
    {
        rgl_rm.return_render_target_texture(m_node_cc60.m_texture);
        m_node_cc60.m_texture = 0;
    }
    if (m_node_cd28.m_texture)
    {
        rgl_rm.return_render_target_texture(m_node_cd28.m_texture);
        m_node_cd28.m_texture = 0;
    }
    if (m_node_cdf0.m_texture)
    {
        rgl_rm.return_render_target_texture(m_node_cdf0.m_texture);
        m_node_cdf0.m_texture = 0;
    }
    if (m_node_ceb8.m_texture)
    {
        rgl_rm.return_render_target_texture(m_node_ceb8.m_texture);
        m_node_ceb8.m_texture = 0;
    }
    if (m_node_d068.m_texture)
    {
        rgl_rm.return_render_target_texture(m_node_d068.m_texture);
        m_node_d068.m_texture = 0;
    }
    if (m_node_d130.m_texture)
    {
        rgl_rm.return_render_target_texture(m_node_d130.m_texture);
        m_node_d130.m_texture = 0;
    }
    if (m_node_d1f8.m_texture)
    {
        rgl_rm.return_render_target_texture(m_node_d1f8.m_texture);
        m_node_d1f8.m_texture = 0;
    }
    if (m_postfx_nodes[0].m_texture)
    {
        rgl_rm.return_render_target_texture(m_postfx_nodes[0].m_texture);
        m_postfx_nodes[0].m_texture = 0;
    }
    if (m_postfx_nodes[1].m_texture)
    {
        rgl_rm.return_render_target_texture(m_postfx_nodes[1].m_texture);
        m_postfx_nodes[1].m_texture = 0;
    }
}

// WBRE_EQUIV _ZN11rglRenderer26reset_postfx_editor_vectorEb: identical field values; GCC merges the selected-parameter float pairs into qword loads/stores and keeps three redundant tail-field stores, where ours uses scalar moves.
void rglRenderer::reset_postfx_editor_vector(bool from_selected)
{
    if (from_selected)
    {
        m_d554 = 0;
        m_d558 = 0;
        m_d55c = 0;
        m_d560 = rgl_selected_postfx_params.m_a0;
        m_d564 = rgl_selected_postfx_params.m_a4;
        m_d568 = rgl_selected_postfx_params.m_a8;
        m_d56c = rgl_selected_postfx_params.m_ac;
        m_d570 = rgl_selected_postfx_params.m_b0;
        m_d574 = rgl_selected_postfx_params.m_b4;
        m_d578 = rgl_selected_postfx_params.m_b8;
        m_d57c = rgl_selected_postfx_params.m_bc;
        m_d580 = rgl_selected_postfx_params.m_c0;
        m_d584 = rgl_selected_postfx_params.m_c4;
        m_d588 = rgl_selected_postfx_params.m_c8;
        m_d58c = rgl_selected_postfx_params.m_cc;
        m_d550 = (float)rgl_selected_postfx_params.m_9c + 0.1f;
    }
    else
    {
        m_d550 = 1.765f;
        m_d554 = 0;
        m_d558 = 0;
        m_d55c = 0;
        m_d560 = 128.0f;
        m_d564 = 1.0f;
        m_d568 = 1.0f;
        m_d56c = 1.0f;
        m_d570 = 1.0f;
        m_d574 = 1.0f;
        m_d578 = 1.0f;
        m_d57c = 1.0f;
        m_d580 = 1.0f;
        m_d584 = 1.0f;
        m_d588 = 1.0f;
        m_d58c = 0.0f;
    }
    m_d590 = 3.1f;
    m_d594 = 16.0f;
    m_d598 = 128.0f;
    m_d59c = 1.0f;
    m_d5a0 = 128.0f;
    m_d5a4 = 10.0f;
    m_d5a8 = 10.0f;
    m_d5ac = 10.0f;
    m_d5b0 = 5.0f;
    m_d5b4 = 10.0f;
    m_d5b8 = 10.0f;
    m_d5bc = 2.0f;
    m_d5c0 = 10.0f;
    m_d5c4 = 10.0f;
    m_d5c8 = 10.0f;
    m_d5cc = 1.0f;
}

// WBRE_EQUIV _ZN11rglRenderer23prepare_render_contextsERKj: identical semantics; GCC hoists the zero
// initialisation of face_data_id out of the flag test and lays out the inner face-id cold blocks
// differently (mov/shr/and vs and/cmp/sbb), plus swaps the m_cacc test branch polarity.
void rglRenderer::prepare_render_contexts(unsigned int const &count)
{
    if (count != 0)
    {
        rglRender_context *ctx = reinterpret_cast<rglRender_context *>(m_contexts);
        for (unsigned int i = 0; i < count; i++)
        {
            if (ctx->num_lights() != 0 && ctx->scene() != 0 && ctx->scene()->m_at_0x3f4 != 0)
            {
                ctx->shadow_context()->update_sun_visibility();
                ctx->m_sun_visibility = ctx->shadow_context()->m_sun_visibility;
            }

            rglRender_context *shadow = ctx->shadow_context();
            for (size_t j = 0; j < (size_t)(shadow->mesh_end() - shadow->mesh_begin()); j++)
            {
                rglMesh *mesh = shadow->mesh_begin()[j];
                rglMesh *base = mesh;
                while (!base->has_own_vertices)
                    base = base->base_mesh;

                if (base->deform_weights.size() == 0)
                    continue;

                unsigned int flags = mesh->material->shader->f_ac;
                int face_data_id;
                if (flags & 0x20000000)
                {
                    face_data_id = (flags >> 30) & 1;
                    if ((int)flags < 0)
                        face_data_id = (flags & 0x40000000) ? 3 : 2;
                }
                else
                {
                    face_data_id = 0;
                }

                mesh->face_data_id = face_data_id;
                mesh->f_2c4 = 1;
                mesh->vertex_data_id = 1;
                add_mesh_to_render(ctx, mesh);
            }

            if (ctx->has_postfx())
            {
                if (rgl_DOF_mode_selected || rgl_HDR_mode_selected)
                {
                    if (ctx->shadow_context()->m_rt_0x00 == 0)
                        m_cacc = 2;
                }

                if (m_cacc > 0)
                {
                    restore_PostFX_Pipeline(ctx->shadow_context(), m_d6a8);
                    m_node_d068.m_at_0xc0 = 0;
                }
            }

            ctx = reinterpret_cast<rglRender_context *>(reinterpret_cast<char *>(ctx) + 0x320);
        }
    }
}

// WBRE_WIP _ZN11rglRenderer23restore_PostFX_PipelineEP17rglRender_contextR20_D3DMULTISAMPLE_TYPE: fails fuzz --runs 1500 --seed 0x3c6ef372fe94f82a (run #49): stop mismatch: target=ret vs ours=fault:0x30000000800c0; was EQUIV: identical call/branch structure for the postFX render-target recreate, MSAA fallback, retry loop and disable paths; GCC orders the parameter saves, frame scratch and several blocks differently
void rglRenderer::restore_PostFX_Pipeline(rglRender_context *ctx, _D3DMULTISAMPLE_TYPE &msaa)
{
    int prev = m_cacc;
    int width = ctx->m_viewport_w;
    int height = ctx->m_viewport_h;
    int fmt;
    int i = 0;
    bool flag = false;
    bool stop = false;
    struct timespec ts;
    rglTexture *rt;

    m_d6a4 = 0x10;
    m_cacc = prev - (prev > 2) - 1;

    if (ctx->m_rt_0x00)
    {
        rgl_rm.return_render_target_texture(ctx->m_rt_0x00);
        if (ctx->m_rt_0x38 == ctx->m_rt_0x00)
            ctx->m_rt_0x38 = 0;
        ctx->m_rt_0x00 = 0;
    }
    if (ctx->m_rt_0x18)
    {
        rgl_rm.return_render_target_texture(ctx->m_rt_0x18);
        if (ctx->m_rt_0x38 == ctx->m_rt_0x18)
            ctx->m_rt_0x38 = 0;
        ctx->m_rt_0x18 = 0;
    }
    if (ctx->m_rt_0x10)
    {
        rgl_rm.return_depth_stencil_surface(ctx->m_rt_0x10);
        if (ctx->m_rt_0x48 == ctx->m_rt_0x10)
            ctx->m_rt_0x48 = 0;
        ctx->m_rt_0x10 = 0;
    }
    if (ctx->m_rt_0x08)
    {
        rgl_rm.return_render_target_texture(ctx->m_rt_0x08);
        ctx->m_rt_0x08 = 0;
    }
    if (ctx->m_rt_0x48)
    {
        rgl_rm.return_depth_stencil_surface(ctx->m_rt_0x48);
        ctx->m_rt_0x48 = 0;
    }

    int &last_width = *(int *)0x19dba18;
    int &last_height = *(int *)0x19dba1c;
    if (height != last_height || width != last_width)
    {
        rgl_rm.garbage_collect_render_target_textures(false);
        last_width = width;
        last_height = height;
    }

    if (!rgl_DOF_mode_selected && !rgl_HDR_mode_selected)
        goto LAB_14f;

    if (ctx->m_at_0x241)
    {
        width = ctx->m_at_0xa4;
        height = ctx->m_at_0xa8;
    }

    fmt = rgl_HDR_mode_selected ? 0x71 : 0x15;

    rt = rgl_rm.get_free_render_target_texture(width, height, (_D3DFORMAT)fmt, 1, 0, D3DMULTISAMPLE_NONE);
    rt->restore_Imp();
    if (!rt->m_loaded)
    {
        rgl_rm.garbage_collect_render_target_textures(true);
        rt->restore_Imp();
    }
    ctx->m_rt_0x00 = rt;

    {
        bool settings_b = false;
        _D3DFORMAT settings_fmt = (_D3DFORMAT)0x4d;
        application_get_settings(&settings_b, &settings_fmt);
        int fmt2 = rgl_HDR_mode_selected ? 0x71 : 0x15;
        if (!rgl_gc.check_msaa_supported(msaa, (_D3DFORMAT)fmt2, (_D3DFORMAT)0x4d, settings_b))
        {
            msaa = D3DMULTISAMPLE_NONE;
            if (m_d6a8 != 0)
            {
                m_d6a8 = D3DMULTISAMPLE_NONE;
                if (m_cacc == 0)
                    m_cacc = 2;
            }
        }
    }

    if (msaa != D3DMULTISAMPLE_NONE)
    {
        if (ctx->m_rt_0x18)
            rgl_rm.return_depth_stencil_surface(ctx->m_rt_0x18);
        if (ctx->m_rt_0x10)
            rgl_rm.return_depth_stencil_surface(ctx->m_rt_0x10);
        ctx->m_rt_0x18 = rgl_rm.get_free_render_target_texture(width, height, (_D3DFORMAT)fmt, 1, 0, msaa);
        ctx->m_rt_0x10 = rgl_rm.get_free_depth_stencil_surface(width, height, (_D3DFORMAT)0x4d, msaa);
        ctx->m_rt_0x18->restore_Imp();
        ctx->m_rt_0x10->restore_Imp();
        if (!ctx->m_rt_0x18 || !ctx->m_rt_0x18->m_loaded || !ctx->m_rt_0x10 || !ctx->m_rt_0x10->m_loaded)
        {
            msaa = D3DMULTISAMPLE_NONE;
            goto LAB_265;
        }
        ctx->m_rt_0x48 = ctx->m_rt_0x10;
        ctx->m_rt_0x38 = ctx->m_rt_0x18;
        if (msaa == D3DMULTISAMPLE_NONE)
            goto LAB_2ae;
        if (rgl_DOF_mode_selected)
            goto LAB_76e;
        goto LAB_346;
    }

LAB_265:
    if (ctx->m_rt_0x38)
        rgl_rm.return_render_target_texture(ctx->m_rt_0x38);
LAB_2ae:
    ctx->m_rt_0x38 = ctx->m_rt_0x00;
    if (ctx->m_rt_0x48)
        rgl_rm.return_depth_stencil_surface(ctx->m_rt_0x48);
    if (rgl_window_manager.m_c38 == width && rgl_window_manager.m_client_height == height)
    {
        ctx->m_rt_0x48 = 0;
    }
    else
    {
        ctx->m_rt_0x48 =
            rgl_rm.get_free_depth_stencil_surface(width, height, (_D3DFORMAT)0x4d, D3DMULTISAMPLE_NONE);
        ctx->m_rt_0x48->restore_Imp();
    }
    if (ctx->m_rt_0x18)
    {
        rgl_rm.return_render_target_texture(ctx->m_rt_0x18);
        ctx->m_rt_0x18 = 0;
    }
    if (ctx->m_rt_0x10)
    {
        rgl_rm.return_depth_stencil_surface(ctx->m_rt_0x10);
        ctx->m_rt_0x10 = 0;
    }
    if (rgl_DOF_mode_selected)
        goto LAB_76e;

LAB_346:
    if (prev > 2)
        goto LAB_7aa;
LAB_350:
    if (!rt->m_loaded)
        goto LAB_8d2;

LAB_35e:
    flag = prev > 2;
    i = 0;

LAB_370:
    if (create_postFX_nodes(width, height, flag, i > 0))
    {
        if (!rgl_DOF_mode_selected && !rgl_HDR_mode_selected)
            goto LAB_550;
        goto LAB_3ab;
    }

    ts.tv_sec = 0;
    ts.tv_nsec = 1000000;
    nanosleep(&ts, 0);
    stop = false;
    if (!rgl_DOF_mode_selected)
        stop = !rgl_HDR_mode_selected;
    ++i;
    if (i > 9)
        goto LAB_6ca;
    if (stop)
        goto LAB_6ca;
    if (rt->m_loaded)
        goto LAB_370;
    if (rgl_DOF_mode_selected)
        goto LAB_3b9;
    if (rgl_HDR_mode_selected)
        goto LAB_6e7;
    goto LAB_550;

LAB_6ca:
    if (rgl_DOF_mode_selected)
    {
        if (stop)
            goto LAB_3b9;
        goto LAB_3ab;
    }
    if (!rgl_HDR_mode_selected)
        goto LAB_550;
    if (stop)
        goto LAB_3ab;
    goto LAB_6e7;

LAB_8d2:
    if (rgl_DOF_mode_selected)
        goto LAB_3b9;
    if (rgl_HDR_mode_selected)
        goto LAB_6e7;
    goto LAB_550;

LAB_3ab:
    if (rt->m_loaded)
    {
        update_postFX_nodes(ctx, rgl_DOF_mode_selected);
        goto LAB_15f;
    }

LAB_3b9:
    rgl_config.m_at_0x124 = 0;
    rgl_config.m_at_0x128 = 0;
    if (rgl_HDR_mode_selected)
        goto LAB_6e7;

LAB_3da:
    if (rgl_DOF_mode_selected)
        goto LAB_571;
    goto LAB_3e7;

LAB_571:
    rgl_DOF_mode_selected = false;
    rgl_post_warning_line("Disabled \"Depth Effects\": Could not create required render target");
    goto LAB_3e7;

LAB_6e7:
    rgl_config.m_at_0x124 = 0;
    rgl_config.m_at_0x128 = 0;
    rgl_config.m_at_0x12c = 0;
    rgl_HDR_mode_selected = false;
    rgl_post_warning_line("Disabled \"HDR Mode\": Could not create required render target");
    rgl_rm.delete_image_textures_for_newconfig(false, true);
    rgl_rm.init_image_textures();
    goto LAB_3da;

LAB_550:
    rgl_config.m_at_0x124 = 0;
    rgl_config.m_at_0x128 = 0;
    if (rgl_DOF_mode_selected)
        goto LAB_571;
    goto LAB_3e7;

LAB_3e7:
    rgl_rm.return_render_target_texture(rt);
    return_postFX_nodes_rt();
    if (ctx->m_rt_0x00)
    {
        rgl_rm.return_render_target_texture(ctx->m_rt_0x00);
        if (ctx->m_rt_0x38 == ctx->m_rt_0x00)
            ctx->m_rt_0x38 = 0;
        ctx->m_rt_0x00 = 0;
    }
    if (ctx->m_rt_0x18)
    {
        rgl_rm.return_render_target_texture(ctx->m_rt_0x18);
        if (ctx->m_rt_0x38 == ctx->m_rt_0x18)
            ctx->m_rt_0x38 = 0;
        ctx->m_rt_0x18 = 0;
    }
    if (ctx->m_rt_0x10)
    {
        rgl_rm.return_depth_stencil_surface(ctx->m_rt_0x10);
        if (ctx->m_rt_0x48 == ctx->m_rt_0x10)
            ctx->m_rt_0x48 = 0;
        ctx->m_rt_0x10 = 0;
    }
    if (ctx->m_rt_0x08)
    {
        rgl_rm.return_render_target_texture(ctx->m_rt_0x08);
        ctx->m_rt_0x08 = 0;
    }
    if (ctx->m_rt_0x48)
        rgl_rm.return_depth_stencil_surface(ctx->m_rt_0x48);

LAB_14f:
    ctx->m_rt_0x38 = 0;
    ctx->m_rt_0x48 = 0;

LAB_15f:
    rgl_rm.garbage_collect_render_target_textures(false);
    for (rglRender_context **p = m_d538_list.m_begin; p != m_d538_list.m_end; ++p)
        *(int *)((char *)*p + 0xc0) = 0;

    return;

LAB_76e:
    {
        rglTexture *dof =
            rgl_rm.get_free_render_target_texture(width, height, (_D3DFORMAT)0x6f, 1, 0, D3DMULTISAMPLE_NONE);
        ctx->m_rt_0x08 = dof;
        dof->restore_Imp();
    }
    if (prev <= 2)
        goto LAB_350;

LAB_7aa:
    {
        rglTexture *textures[4] = {ctx->m_rt_0x00, ctx->m_rt_0x18, ctx->m_rt_0x10, ctx->m_rt_0x08};
        for (int k = 0; k < 4; ++k)
        {
            rglTexture *t = textures[k];
            if (!t)
                continue;
            if (t->m_level == 1)
                t->get_top_surface();
            else if (t->m_level == 2)
                t->get_depth_stencil_handle();
        }
    }
    goto LAB_350;
}

void rglRenderer::restore_hardcoded_fxs()
{
    if (rgl_HLSL_mode == 0)
        return;
    using_call_vectors_cs.enter(true);
    struct guard
    {
        ~guard()
        {
            using_call_vectors_cs.leave(true);
        }
    } g;
    {
        directx_thread_call call;
        call.code = 9;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
}

rglString get_final_node_name(bool first, int n, bool last);

struct rglMT_renderer_real_mesh_access_data
{
    char pad_0[0x30];
    float m_at_0x30;
};

rglMT_renderer_real_mesh_access_data rgl_mt_renderer_real_mesh_access;

struct rglConfig_field_12c
{
    char pad_0[0x12c];
    int m_value;
};

// WBRE_EQUIV _ZN11rglRenderer19check_dof_blur_nodeEP17rglRender_contextRKf: identical code and control flow; GCC assigns the m_d6a4/m_node_cfa0.m_at_0xc0/config temporaries to different caller-saved registers (eax/ecx/edx permutation).
void rglRenderer::check_dof_blur_node(rglRender_context *ctx, float const &blur)
{
    if (!rgl_DOF_mode_selected)
        return;

    float focus = ctx->m_at_0x70;
    if (focus > -0.0001f && focus < 0.0001f)
    {
        if (m_node_cfa0.m_at_0xc0 != 0)
            return;

        rglString name =
            get_final_node_name(false, rgl_HDR_mode_selected ? rgl_config.m_at_0x128 : 0,
                                reinterpret_cast<rglConfig_field_12c *>(&rgl_config)->m_value > 0);
        m_postfx_nodes[2].m_name = name;
        m_postfx_nodes[2].m_at_0xa8 = 0;
        if (m_postfx_nodes[2].m_texture)
        {
            rgl_rm.return_render_target_texture(m_postfx_nodes[2].m_texture);
            m_postfx_nodes[2].m_texture = 0;
        }
        m_postfx_nodes[2].m_width = 0;
        m_postfx_nodes[2].m_height = 0;
        m_postfx_nodes[2].m_at_0xb8 = -2;
        m_postfx_nodes[2].m_at_0xbc = -2;
        m_postfx_nodes[2].m_at_0xc4 = 5;
        update_postFX_nodes(ctx, false);
        m_node_cfa0.m_at_0xc0 = 2;
    }
    else
    {
        float value = ctx->m_at_0x74;
        if (m_d6a4 == 0)
            value = (value - rgl_mt_renderer_real_mesh_access.m_at_0x30) * blur +
                    rgl_mt_renderer_real_mesh_access.m_at_0x30;

        rglOpenGL_effect *effect = m_cac0;
        int state = m_node_cfa0.m_at_0xc0;
        rgl_mt_renderer_real_mesh_access.m_at_0x30 = value;
        effect->m_at_0x128 = value;
        effect->m_at_0x150 = focus;
        if (state <= 0)
            return;

        rglString name =
            get_final_node_name(true, rgl_HDR_mode_selected ? rgl_config.m_at_0x128 : 0,
                                reinterpret_cast<rglConfig_field_12c *>(&rgl_config)->m_value > 0);
        m_postfx_nodes[2].m_name = name;
        m_postfx_nodes[2].m_at_0xa8 = 0;
        if (m_postfx_nodes[2].m_texture)
        {
            rgl_rm.return_render_target_texture(m_postfx_nodes[2].m_texture);
            m_postfx_nodes[2].m_texture = 0;
        }
        int saved = m_d518;
        m_postfx_nodes[2].m_width = 0;
        m_postfx_nodes[2].m_height = 0;
        m_postfx_nodes[2].m_at_0xbc = -3;
        m_postfx_nodes[2].m_at_0xc4 = 5;
        m_postfx_nodes[2].m_at_0xb8 = saved;
        update_postFX_nodes(ctx, true);
        m_node_cfa0.m_at_0xc0 = 0;
    }
}

// WBRE_EQUIV _ZN11rglRenderer32add_render_context_to_this_frameEP17rglRender_context: identical semantics (resize+shift front insert, push_back tail insert); GCC 5.4 at -O2 keeps std::vector _M_emplace_back_aux/_M_default_append as out-of-line calls while the target has them inlined, so ours is shorter and avoids the target's non-canaried frame.
void rglRenderer::add_render_context_to_this_frame(rglRender_context *ctx)
{
    if (ctx->m_at_0x240 != 0)
        return;
    if (ctx->m_at_0x248 == 0)
        return;

    if (ctx->m_at_0x21d & 0x10)
    {
        m_active_contexts.push_back(ctx);
    }
    else
    {
        m_active_contexts.resize(m_active_contexts.size() + 1);
        for (int i = (int)m_active_contexts.size() - 1; i > 0; --i)
            m_active_contexts[i] = m_active_contexts[i - 1];
        m_active_contexts[0] = ctx;
    }

    ctx->m_at_0x240 = 1;
}

// WBRE_WIP _ZN11rglRenderer18add_mesh_to_renderEP17rglRender_contextP7rglMesh: identical slot/block/index bookkeeping, same block init fields and same two std::vector push_backs; binding the computed slot pointer to push_back's const& makes GCC 5.4 materialise a reference temporary, so -fstack-protector-strong canaries our frame (the target has none) and it rotates the block-init loop one store earlier. [demoted seed=0x7b4601fe93043e91: run #1 (small): return (i64) differs: target=0x20000000b vs ours=0x0]
// Queue one mesh for rendering in ctx's frame. The meshes live in blocks of 256
// rglMesh_render_slot; the context gets a pointer to the individual slot.
void rglRenderer::add_mesh_to_render(rglRender_context *ctx, rglMesh *mesh)
{
    if (ctx->shadow_context() == 0)
        add_render_context_to_this_frame(ctx);

    rglMesh_render_slot *slot = m_mesh_blocks[m_c8d8] + m_c8dc;
    slot->m_mesh = mesh;
    m_c8dc = m_c8dc + 1;

    if ((unsigned int)m_c8dc > 0xff)
    {
        m_c8d8 = m_c8d8 + 1;
        if ((size_t)m_c8d8 >= m_mesh_blocks.size())
        {
            rglMesh_render_slot *block =
                static_cast<rglMesh_render_slot *>(::operator new(256 * sizeof(rglMesh_render_slot)));
            ::memset(block, 0, 256 * sizeof(rglMesh_render_slot));
            for (int i = 0; i < 256; i++)
            {
                block[i].m_at_0x38 = -1;
                block[i].m_at_0x3c = 0;
                block[i].m_at_0x40 = 0;
                block[i].m_at_0x44 = 0;
                block[i].m_at_0x48 = -1;
                block[i].m_at_0x4c = 0;
                block[i].m_at_0x50 = 0;
                block[i].m_at_0x54 = 0;
                block[i].m_at_0x120 = 0;
            }
            m_mesh_blocks.push_back(block);
        }
        m_c8dc = 0;
    }

    void *queued = slot;
    ctx->mesh_slot_list()->push_back(queued);
}
