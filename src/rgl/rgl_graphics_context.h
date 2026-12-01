// Reconstructed rglGraphics_context: the GL device context. Only the members
// actually read/written by the reconstructed methods are pinned; the rest is pad.

#ifndef WBRE_RGL_GRAPHICS_CONTEXT_H
#define WBRE_RGL_GRAPHICS_CONTEXT_H

#include "rgl_gl_common.h"

class rglGraphics_context
{
  public:
    // Deferred resource-deletion queue entry points (bodies in
    // rgl_graphics_context.cpp); other units call these on the global rgl_gc.
    void delete_buffers(unsigned int id);
    void delete_textures(unsigned int id);
    void delete_render_buffers(unsigned int id);
    void delete_shader(unsigned int id);
    void delete_program(unsigned int id);

    bool check_msaa_supported(_D3DMULTISAMPLE_TYPE, _D3DFORMAT, _D3DFORMAT, bool);
    int set_scissor_rect(const tagRECT *rect);
    void set_alpha_test_mode(int mode);
    void update_supported_postfx_msaa_array();
    void update_supported_pure_msaa_array();

  private:
    char pad_a_[0x48];       // 0x00
    int m_alpha_test_mode;   // 0x48
    char pad_b_[0x23c];      // 0x4c
    void *m_postfx_msaa_src; // 0x288
    void *m_postfx_msaa;     // 0x290
    char pad_c_[0x08];       // 0x298
    void *m_pure_msaa_src;   // 0x2a0
    void *m_pure_msaa;       // 0x2a8
    char pad_d_[0x260];      // 0x2b0
    float m_alpha_ref;       // 0x510
};

#endif
