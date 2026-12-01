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
extern "C"
{
    void glBindTexture(unsigned int target, unsigned int texture);
    void glTexParameteri(unsigned int target, unsigned int pname, int param);
    void glTexEnvf(unsigned int target, unsigned int pname, float param);
    void glTexParameterf(unsigned int target, unsigned int pname, float param);
}
extern void (*__glewActiveTexture)(unsigned int);
unsigned int d3d_texture_address_mode_to_gl_texture_address_mode(int);

static void set_texture_sampler(rglGraphics_context *ctx, int unit, int handle, SamplerState *state,
                                unsigned int flags)
{
    unsigned int *s = (unsigned int *)state;
    (*__glewActiveTexture)((unsigned int)unit + 0x84c0);
    glBindTexture(0x84c0, (unsigned int)handle);
    if (s[2] == 0 || (flags & 1) != 0)
    {
        if (s[0] < 2)
            glTexParameteri(0x84c0, 0x2801, 0x2600);
        else if (s[0] == 2)
            glTexParameteri(0x84c0, 0x2801, 0x2601);
        else if (s[0] == 3)
        {
            glTexParameteri(0x84c0, 0x2801, 0x2601);
            glTexParameterf(*(float *)(ctx + 0xf0), 0x84c0, 0x84fe);
        }
    }
    else
    {
        if (s[0] == 3)
        {
            glTexParameteri(0x84c0, 0x2801, 0x2703);
            glTexParameterf(*(float *)(ctx + 0xf0), 0x84c0, 0x84fe);
        }
        else if (s[0] == 1)
            glTexParameteri(0x84c0, 0x2801, 0x2701);
        else if (s[0] == 2)
            glTexParameteri(0x84c0, 0x2801, 0x2703);
        else if (s[0] == 3)
        {
            glTexParameteri(0x84c0, 0x2801, 0x2703);
            glTexParameterf(*(float *)(ctx + 0xf0), 0x84c0, 0x84fe);
        }
    }
    unsigned int t = s[1];
    if (t < 2)
        glTexParameteri(0x84c0, 0x2800, 0x2600);
    else if (t == 2)
        glTexParameteri(0x84c0, 0x2800, 0x2601);
    else if (t == 3)
    {
        glTexParameteri(0x84c0, 0x2800, 0x2601);
        glTexParameterf(*(float *)(ctx + 0xf0), 0x84c0, 0x84fe);
    }
    unsigned int am = d3d_texture_address_mode_to_gl_texture_address_mode((int)s[3]);
    glTexParameteri(0x84c0, 0x2802, (int)am);
    glTexParameteri(0x84c0, 0x2803, (int)am);
    glTexEnvf(s[5], 0x8500, 1.0f);
}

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
    set_texture_sampler(this, 9, handle, m_diffuse_sampler_state, 0);
}

int rglGraphics_context::set_depth_stencil_surface(int)
{
    failedAssert("/home/taleworlds/Develop/MBExp/rgl/rglGraphics_context.cpp", 953, "Not implemented yet!");
    return 0;
}

void rglGraphics_context::update_supported_pure_msaa_array()
{
    _D3DFORMAT f = (_D3DFORMAT)0x4d;
    bool b = false;
    m_pure_msaa = m_pure_msaa_src;
    application_get_settings(&b, &f);
}
