// Reconstructed rglRender_context: the per-frame render context. The layout is
// pinned to the disassembly. The destructor owns four pointers (0x20, 0x228,
// 0x258, 0x278) freed with operator delete; cleanup() frees the render-target /
// depth-stencil textures (0x00..0x48), the nested context (0x68) and the
// callback (0x78), and drives the two pointer arrays (0x258/0x260, 0x278/0x280).
// The m_flag byte (0x61) makes cleanup() idempotent and is set by rglShadowmap's
// destructor so the inherited context skips its own cleanup. Members are laid
// out strictly in declaration order, so m_flag (public) sits between the 0x48
// texture and the 0x68 context.

#ifndef WBRE_RGL_RENDER_CONTEXT_H
#define WBRE_RGL_RENDER_CONTEXT_H

class rglTexture;

// Interface whose second virtual (vtable offset 8) cleanup() invokes on each
// element of the 0x278/0x280 array and on the 0x78 member. No virtual
// destructor, so the called method sits at offset 8.
class rglRender_callback
{
  public:
    virtual void on_frame_begin() = 0; // vtable[0] (offset 0)
    virtual void on_frame_end() = 0;   // vtable[1] (offset 8)
};

class rglRender_context
{
  public:
    ~rglRender_context();
    void cleanup();
    void pre_process_for_textures(bool const &b);

    rglTexture *m_rt_0x00; // 0x00
    rglTexture *m_rt_0x08; // 0x08
    rglTexture *m_rt_0x10; // 0x10
    rglTexture *m_rt_0x18; // 0x18

  private:
    void *m_at_0x20;       // 0x20
    char pad1_[0x10];      // 0x28
    rglTexture *m_rt_0x38; // 0x38
    rglTexture *m_rt_0x40; // 0x40
    rglTexture *m_rt_0x48; // 0x48
    char pad2_[0x11];      // 0x50

  public:
    unsigned char m_flag; // 0x61

  private:
    char pad3_[0x06];              // 0x62
    rglRender_context *m_at_0x68;  // 0x68
    char pad4_[0x08];              // 0x70
    rglRender_callback *m_at_0x78; // 0x78
    char pad5_[0x1a8];             // 0x80
    void *m_at_0x228;              // 0x228
    char pad6a_[0x14];             // 0x230

  public:
    int m_at_0x244; // 0x244

  private:
    char pad6b_[0x10]; // 0x248
    void *m_at_0x258;  // 0x258 (scene array begin)
    void *m_at_0x260;  // 0x260 (scene array end)
    char pad7_[0x10];  // 0x268
    void *m_at_0x278;  // 0x278 (callback array begin)
    void *m_at_0x280;  // 0x280 (callback array end)
    char pad8_[0x10];  // 0x288
    int m_at_0x298;    // 0x298
    char pad9_[0x84];  // 0x29c (0x2a0 to 0x320)
};

#endif
