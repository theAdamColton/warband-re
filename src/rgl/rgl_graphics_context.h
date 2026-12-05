// Reconstructed rglGraphics_context: the GL device context. Only the members
// actually read/written by the reconstructed methods are pinned; the rest is pad.

#ifndef WBRE_RGL_GRAPHICS_CONTEXT_H
#define WBRE_RGL_GRAPHICS_CONTEXT_H

#include "rgl_gl_common.h"
#include "rgl_io.h"

// Current depth/stencil state (the global cache the renderer compares against).
struct rglDepth_stencil_state
{
    char pad_0[1];     // 0x00
    bool m_depth_test; // 0x01
    char pad_2[3];     // 0x02
    bool m_depth_mask; // 0x05
};

class rglShadowmap;

class rglGraphics_context
{
    friend class rglShadowmap;

  public:
    ~rglGraphics_context();

    void initialize();
    void initialize_Imp();
    void terminate();

    // Deferred resource-deletion queue entry points (bodies in
    // rgl_graphics_context.cpp); other units call these on the global rgl_gc.
    void delete_buffers(unsigned int id);
    void delete_textures(unsigned int id);
    void delete_render_buffers(unsigned int id);
    void delete_shader(unsigned int id);
    void delete_program(unsigned int id);

    void set_sampler_state(int unit, int handle, SamplerState *state, unsigned int flags);
    void restore_sampler_states();
    int set_depth_stencil_surface(int);
    void set_diffuse_texture_earlyz(int handle);

    void restore_device();
    void invalidate_resources();

    bool check_msaa_supported(_D3DMULTISAMPLE_TYPE, _D3DFORMAT, _D3DFORMAT, bool);
    int set_scissor_rect(const tagRECT *rect);
    void set_alpha_test_mode(int mode);
    void set_alpha_blend_mode(rglAlpha_blend_mode mode);
    int set_vertex_declaration(int decl, rglOpenGL_effect *effect = 0);
    void update_supported_postfx_msaa_array();
    void update_supported_pure_msaa_array();

  private:
    char pad_0[0x08];         // 0x00
    int m_at_0x08;            // 0x08
    int m_at_0x0c;            // 0x0c
    int m_at_0x10;            // 0x10
    char pad_a_[0x48 - 0x14]; // 0x14
    int m_alpha_test_mode;    // 0x48
    char pad_4c[0xe0 - 0x4c]; // 0x4c

  public:
    int m_e0; // 0xe0

  private:
    char pad_e4[0xec - 0xe4]; // 0xe4
    bool m_at_0xec;           // 0xec
    char pad_ed[0xf8 - 0xed]; // 0xed

  public:
    int m_at_0xf8; // 0xf8

  private:
    char pad_fc[0x100 - 0xfc]; // 0xfc

  public:
    unsigned int m_at_0x100; // 0x100 default framebuffer handle
    unsigned int m_at_0x104; // 0x104 depth/stencil renderbuffer handle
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
    char pad_d_[0x510 - 0x2b0];           // 0x2b0
    float m_alpha_ref;                    // 0x510
    char pad_514[0xb50 - 0x514];          // 0x514
    float m_shadow_inv_size;              // 0xb50
    char pad_b54[0xb90 - 0xb54];          // 0xb54
    float m_shadow_size;                  // 0xb90
    char pad_b94[0xfb8 - 0xb94];          // 0xb94
    bool m_at_0xfb8;                      // 0xfb8
    char pad_fb9[0xfc0 - 0xfb9];          // 0xfb9
};

inline void rglGraphics_context::initialize_Imp()
{
    int flags = (rgl_config.m_at_0xbc == 0 ? 0x1001 : 0) + 6;

    if (SDL_Init(0x7231) < 0)
        rgl_log << "SDL initialization failed: " << SDL_GetError() << " \n";

    if (rgl_config.m_at_0xf4 < 1)
    {
        if (rgl_config.m_at_0xbc != 0)
        {
            rgl_config.m_at_0xf4 = 0x500;
            rgl_config.m_at_0xf8 = 0x2d0;
        }
        else
        {
            SDL_Rect rect;
            SDL_GetDisplayBounds(0, &rect);
            rgl_config.m_at_0xf4 = rect.w;
            rgl_config.m_at_0xf8 = rect.h;
        }
    }
    if (rgl_config.m_at_0xbc == 0)
    {
        SDL_Rect rect;
        SDL_GetDisplayBounds(0, &rect);
        rgl_config.m_at_0xf4 = rect.w;
        rgl_config.m_at_0xf8 = rect.h;
    }

    int width = rgl_config.m_at_0xf4;
    int height = rgl_config.m_at_0xf8;
    main_window = SDL_CreateWindow("Mount&Blade Warband", 0x2fff0000, 0x2fff0000, width, height, flags);

    SDL_GL_SetAttribute(0x15, 2); // core profile
    SDL_GL_SetAttribute(0x11, 2); // major version
    SDL_GL_SetAttribute(0x12, 1); // minor version
    SDL_GL_SetAttribute(5, 1);    // double buffer
    SDL_GL_SetAttribute(6, 0x18); // depth size
    if (rgl_config.m_at_0x100 > 0)
    {
        SDL_GL_SetAttribute(0xd, 1); // multisample buffers
        SDL_GL_SetAttribute(0xe, rgl_config.m_at_0x100);
    }
    if (rgl_config.m_at_0x10c)
        SDL_GL_SetSwapInterval(1);
    else
        SDL_GL_SetSwapInterval(0);

    main_context = SDL_GL_CreateContext(main_window);
    SDL_GL_MakeCurrent(main_window, main_context);

    glewExperimental = 1;
    int err = glewInit();
    if (err != 0)
        rgl_log << "GLEW initialization failed: " << (glewGetErrorString(err) != 0) << "\n";

    // Unit quad in clip space, uploaded as a static vertex buffer.
    float quad[12] = {-1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, -1.0f, 0.0f, -1.0f, -1.0f, 0.0f};
    __glewGenBuffers(1, &m_at_0x108);
    __glewBindBuffer(0x8892, m_at_0x108);
    __glewBufferData(0x8892, 0x30, quad, 0x88e4);

    __glewGenFramebuffers(1, &m_at_0x100);
    __glewGenRenderbuffers(1, &m_at_0x104);
    __glewBindRenderbuffer(0x8d41, m_at_0x104);
    __glewRenderbufferStorage(0x8d41, 0x81a6, rgl_config.m_at_0xf4, rgl_config.m_at_0xf8);
    __glewBindRenderbuffer(0x8d41, 0);

    m_at_0xf8 = 0;
}

inline rglGraphics_context::~rglGraphics_context()
{
    if (m_pure_msaa_src)
        operator delete(m_pure_msaa_src);
    if (m_postfx_msaa_src)
        operator delete(m_postfx_msaa_src);
}

#endif
