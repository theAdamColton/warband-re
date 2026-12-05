// Reconstructed rglGraphics_context member functions.
//
// The delete_*() methods queue a deferred DirectX-thread call onto the global
// directx_calls vector: take the shared call-vector critical section, build a
// stack directx_thread_call (opcode in code, the resource handle in param),
// emplace it (C++11 emplace_back taking a directx_thread_call&&), then release
// the section. A local scope guard releases the section on scope exit, so it
// runs on the normal path and in the unwind cleanup alike.

#include <utility>

#include "rgl_graphics_context.h"

void rglGraphics_context::delete_buffers(unsigned int id)
{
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
        call.code = 0x11;
        call.param = id;
        directx_calls.emplace_back(std::move(call));
    }
}

void rglGraphics_context::delete_textures(unsigned int id)
{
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
        call.code = 0x12;
        call.param = id;
        directx_calls.emplace_back(std::move(call));
    }
}

void rglGraphics_context::delete_render_buffers(unsigned int id)
{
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
        call.code = 0x13;
        call.param = id;
        directx_calls.emplace_back(std::move(call));
    }
}

void rglGraphics_context::delete_shader(unsigned int id)
{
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
        call.code = 0x14;
        call.param = id;
        directx_calls.emplace_back(std::move(call));
    }
}

void rglGraphics_context::delete_program(unsigned int id)
{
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
        call.code = 0x15;
        call.param = id;
        directx_calls.emplace_back(std::move(call));
    }
}

int rglGraphics_context::set_scissor_rect(const tagRECT *rect)
{
    glScissor(rect->left, rgl_window_manager.m_client_height - rect->bottom, rect->right - rect->left,
              rect->bottom - rect->top);
    return 0;
}

void rglGraphics_context::set_alpha_test_mode(int mode)
{
    if (mode != m_alpha_test_mode)
    {
        if (mode)
        {
            if (mode == 1)
                m_alpha_ref = 0.03125f;
            else if (mode == 2)
                m_alpha_ref = 0.53125f;
            else
                m_alpha_ref = 0.98046875f;
        }
    }
    m_alpha_test_mode = mode;
}

bool rglGraphics_context::check_msaa_supported(_D3DMULTISAMPLE_TYPE, _D3DFORMAT, _D3DFORMAT, bool)
{
    return false;
}

void rglGraphics_context::update_supported_postfx_msaa_array()
{
    _D3DFORMAT f = (_D3DFORMAT)0x4d;
    bool b = false;
    m_postfx_msaa = m_postfx_msaa_src;
    application_get_settings(&b, &f);
}

// Shared tail-call target for set_sampler_state and set_diffuse_texture_earlyz:
// binds a texture and configures sampler state from the SamplerState table entry.
// 521B in the target; not yet in scope for the gate (no symbol).
// Defined at 0xe4da20 in the original TU; forward-declared so set_sampler_state tail-calls it.
static void set_texture_sampler(rglGraphics_context *ctx, int unit, int handle, SamplerState *state,
                                unsigned int flags);

void rglGraphics_context::set_sampler_state(int unit, int handle, SamplerState *state, unsigned int flags)
{
    if (handle == 0)
        return;
    set_texture_sampler(this, unit, handle, state, flags);
}

void rglGraphics_context::set_diffuse_texture_earlyz(int handle)
{
    if (handle == 0)
        return;
    set_texture_sampler(this, 9, handle, (SamplerState *)m_ptrs_0x158[9], 0);
}

// WBRE_EQUIV _ZN19rglGraphics_context22restore_sampler_statesEv: same two delete-and-zero pointer walks and the same 21 sampler objects with identical field values/conditionals; GCC picks different loop pointer registers and schedules the config-conditional object branches differently (1823 vs 1674 bytes)
void rglGraphics_context::restore_sampler_states()
{
    void **p = m_ptrs_0x158;
    void **end = m_ptrs_0x1d8;
    do
    {
        if (*p)
        {
            operator delete(*p);
            *p = 0;
        }
    } while (++p != end);

    end = m_ptrs_0x200;
    do
    {
        if (*p)
        {
            operator delete(*p);
            *p = 0;
        }
    } while (++p != end);

    SamplerState *s;
    bool hq;

    s = new SamplerState;
    s->min_filter = 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 3;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = false;
    m_ptrs_0x1d8[0] = s;

    s = new SamplerState;
    s->min_filter = 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 3;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = false;
    m_ptrs_0x1d8[1] = s;

    s = new SamplerState;
    s->min_filter = 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 3;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = false;
    m_ptrs_0x1d8[2] = s;

    s = new SamplerState;
    s->min_filter = 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 3;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = false;
    m_ptrs_0x1d8[3] = s;

    s = new SamplerState;
    s->min_filter = 1;
    s->mag_filter = 1;
    s->mip_filter = 1;
    s->address_u = 3;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = false;
    m_ptrs_0x1d8[4] = s;

    s = new SamplerState;
    s->min_filter = 1;
    s->mag_filter = 1;
    s->mip_filter = 0;
    s->address_u = 3;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = false;
    m_ptrs_0x158[7] = s;

    s = new SamplerState;
    s->min_filter = 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 3;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = true;
    m_ptrs_0x158[10] = s;

    s = new SamplerState;
    s->min_filter = 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 1;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = true;
    m_ptrs_0x158[11] = s;

    s = new SamplerState;
    s->min_filter = 2;
    s->mag_filter = 2;
    s->mip_filter = 0;
    s->address_u = 4;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = false;
    m_ptrs_0x158[12] = s;

    hq = rgl_config.m_at_0x3c != 0 && m_at_0xec;
    s = new SamplerState;
    s->min_filter = hq ? 3 : 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 1;
    s->anisotropy = hq ? 4 : 0;
    s->lod_bias = 0;
    s->srgb = true;
    m_ptrs_0x158[9] = s;

    s = new SamplerState;
    s->min_filter = 0;
    s->mag_filter = 0;
    s->mip_filter = 0;
    s->address_u = 1;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = true;
    m_ptrs_0x158[13] = s;

    hq = rgl_config.m_at_0x3c != 0 && m_at_0xec;
    s = new SamplerState;
    s->min_filter = hq ? 3 : 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 3;
    s->anisotropy = hq ? 4 : 0;
    s->lod_bias = 0;
    s->srgb = true;
    m_ptrs_0x158[14] = s;

    hq = rgl_config.m_at_0x3c != 0 && m_at_0xec;
    s = new SamplerState;
    s->min_filter = hq ? 3 : 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 3;
    s->anisotropy = hq ? 4 : 0;
    s->lod_bias = -1082130432; // -1.0f
    s->srgb = true;
    m_ptrs_0x158[15] = s;

    hq = rgl_config.m_at_0x3c != 0 && m_at_0xec;
    s = new SamplerState;
    s->min_filter = hq ? 3 : 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 1;
    s->anisotropy = hq ? 4 : 0;
    s->lod_bias = 0;
    s->srgb = true;
    m_ptrs_0x158[2] = s;

    s = new SamplerState;
    s->min_filter = 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 3;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = true;
    m_ptrs_0x158[0] = s;

    hq = rgl_config.m_at_0x3c != 0 && m_at_0xec;
    s = new SamplerState;
    s->min_filter = 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 1;
    s->anisotropy = hq ? 4 : 0;
    s->lod_bias = 0;
    s->srgb = true;
    m_ptrs_0x158[1] = s;

    s = new SamplerState;
    s->min_filter = 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 1;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = false;
    m_ptrs_0x158[3] = s;

    s = new SamplerState;
    s->min_filter = 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 1;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = false;
    m_ptrs_0x158[4] = s;

    s = new SamplerState;
    s->min_filter = 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 3;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = false;
    m_ptrs_0x158[5] = s;

    s = new SamplerState;
    s->min_filter = 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 3;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = false;
    m_ptrs_0x158[6] = s;

    s = new SamplerState;
    s->min_filter = 2;
    s->mag_filter = 2;
    s->mip_filter = 2;
    s->address_u = 3;
    s->anisotropy = 0;
    s->lod_bias = 0;
    s->srgb = false;
    m_ptrs_0x158[8] = s;

    if (rgl_HLSL_mode != 0)
    {
        m_at_0xfb8 = true;
        m_at_0x08 = 0;
        m_at_0x0c = 0;
        m_at_0x10 = 0;
    }
}

void rglGraphics_context::set_alpha_blend_mode(rglAlpha_blend_mode mode)
{
    rglBlendState *state = (rglBlendState *)m_ptrs_0x200[(int)mode];
    if (state != m_current_blend_state)
    {
        if (state->enabled)
        {
            glEnable(0xbe2);
            __glewBlendEquation(d3d_blend_op_to_gl_blend_op(state->d3d_blend_op));
            glBlendFunc(d3d_blend_to_gl_blend(state->d3d_blend), d3d_blend_to_gl_blend(state->d3d_blend_sep));
        }
        else
        {
            glDisable(0xbe2);
        }
        m_current_blend_state = state;
    }
}

int rglGraphics_context::set_depth_stencil_surface(int)
{
    failedAssert("/home/taleworlds/Develop/MBExp/rgl/rglGraphics_context.cpp", 953, "Not implemented yet!");
    return 0;
}

void rglGraphics_context::initialize()
{
    {
        using_call_vectors_cs.enter(true);
        struct guard
        {
            ~guard()
            {
                using_call_vectors_cs.leave(true);
            }
        } g;
        directx_thread_call call;
        call.code = 0x0f;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
    wait_directx_operations();
}

void rglGraphics_context::terminate()
{
    {
        using_call_vectors_cs.enter(true);
        struct guard
        {
            ~guard()
            {
                using_call_vectors_cs.leave(true);
            }
        } g;
        directx_thread_call call;
        call.code = 0x10;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
    wait_directx_operations();
}

void rglGraphics_context::update_supported_pure_msaa_array()
{
    _D3DFORMAT f = (_D3DFORMAT)0x4d;
    bool b = false;
    m_pure_msaa = m_pure_msaa_src;
    application_get_settings(&b, &f);
}

// Drops every cached GL resource: the object pointer arrays are zeroed after
// each delete so a second call is a no-op.
// WBRE_EQUIV _ZN19rglGraphics_context20invalidate_resourcesEv: same five pointer-walk delete-and-zero ranges (0x158, 0x1d8, 0x228..0x240 singles, 0x200, 0x248) in the same order; ours is 306B vs the target's 298B, only register roles in the first two loops and loop padding differ
void rglGraphics_context::invalidate_resources()
{
    void **p = m_ptrs_0x158;

    void **end = m_ptrs_0x1d8;
    do
    {
        if (*p)
        {
            operator delete(*p);
            *p = 0;
        }
    } while (++p != end);

    end = m_ptrs_0x200;
    do
    {
        if (*p)
        {
            operator delete(*p);
            *p = 0;
        }
    } while (++p != end);

    if (m_ptr_0x228)
    {
        operator delete(m_ptr_0x228);
        m_ptr_0x228 = 0;
    }
    if (m_ptr_0x230)
    {
        operator delete(m_ptr_0x230);
        m_ptr_0x230 = 0;
    }
    if (m_ptr_0x238)
    {
        operator delete(m_ptr_0x238);
        m_ptr_0x238 = 0;
    }
    if (m_ptr_0x240)
    {
        operator delete(m_ptr_0x240);
        m_ptr_0x240 = 0;
    }

    end = m_ptrs_0x200 + 5;
    do
    {
        if (*p)
        {
            operator delete(*p);
            *p = 0;
        }
    } while (++p != end);

    end = m_ptrs_0x248 + 5;
    do
    {
        if (*p)
        {
            operator delete(*p);
            *p = 0;
        }
    } while (++p != end);
}
