// Reconstructed rglGraphics_context: the GL device context. Only the members
// actually read/written by the reconstructed methods are pinned; the rest is pad.

#ifndef WBRE_RGL_GRAPHICS_CONTEXT_H
#define WBRE_RGL_GRAPHICS_CONTEXT_H

#include "rgl_gl_common.h"

// Current depth/stencil state (the global cache the renderer compares against).
struct rglDepth_stencil_state
{
    char pad_0[1];     // 0x00
    bool m_depth_test; // 0x01
    char pad_2[3];     // 0x02
    bool m_depth_mask; // 0x05
};

class rglGraphics_context
{
  public:
    ~rglGraphics_context();

    void initialize();
    void terminate();

    // Deferred resource-deletion queue entry points (bodies in
    // rgl_graphics_context.cpp); other units call these on the global rgl_gc.
    void delete_buffers(unsigned int id);
    void delete_textures(unsigned int id);
    void delete_render_buffers(unsigned int id);
    void delete_shader(unsigned int id);
    void delete_program(unsigned int id);

    void set_sampler_state(int unit, int handle, SamplerState *state, unsigned int flags);
    int set_depth_stencil_surface(int);
    void set_diffuse_texture_earlyz(int handle);

    void restore_device();
    void invalidate_resources();

    bool check_msaa_supported(_D3DMULTISAMPLE_TYPE, _D3DFORMAT, _D3DFORMAT, bool);
    int set_scissor_rect(const tagRECT *rect);
    void set_alpha_test_mode(int mode);
    void set_alpha_blend_mode(rglAlpha_blend_mode mode);
    void update_supported_postfx_msaa_array();
    void update_supported_pure_msaa_array();

  private:
    char pad_a_[0x48];        // 0x00
    int m_alpha_test_mode;    // 0x48
    char pad_4c[0xe0 - 0x4c]; // 0x4c

  public:
    int m_e0; // 0xe0

  private:
    char pad_e4[0x100 - 0xe4]; // 0xe4

  public:
    unsigned int m_at_0x100; // 0x100 default framebuffer handle

  private:
    char pad_104[0x108 - 0x104]; // 0x104

  public:
    unsigned int m_at_0x108; // 0x108 quad VBO handle

  private:
    char pad_10c[0x158 - 0x10c]; // 0x10c
    void *m_ptrs_0x158[16];      // 0x158
    void *m_ptrs_0x1d8[5];       // 0x1d8
    void *m_ptrs_0x200[5];       // 0x200
    void *m_ptr_0x228;           // 0x228
    void *m_ptr_0x230;           // 0x230
    void *m_ptr_0x238;           // 0x238
    void *m_ptr_0x240;           // 0x240
    void *m_ptrs_0x248[5];       // 0x248
  public:
    rglDepth_stencil_state *m_at_0x270; // 0x270 currently bound depth/stencil state

  private:
    rglBlendState *m_current_blend_state; // 0x278
    char pad_280[0x288 - 0x280];          // 0x280
    void *m_postfx_msaa_src;              // 0x288
    void *m_postfx_msaa;                  // 0x290
    char pad_c_[0x08];                    // 0x298
    void *m_pure_msaa_src;                // 0x2a0
    void *m_pure_msaa;                    // 0x2a8
    char pad_d_[0x260];                   // 0x2b0
    float m_alpha_ref;                    // 0x510
};

inline rglGraphics_context::~rglGraphics_context()
{
    if (m_pure_msaa_src)
        operator delete(m_pure_msaa_src);
    if (m_postfx_msaa_src)
        operator delete(m_postfx_msaa_src);
}

#endif
