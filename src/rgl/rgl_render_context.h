// Reconstructed rglRender_context: the per-frame render context. The layout is
// pinned to the disassembly (four owned pointers deleted by the destructor at
// 0x20, 0x228, 0x258, 0x278); everything else is pad. cleanup() is a separate
// pending method the destructor calls first.

#ifndef WBRE_RGL_RENDER_CONTEXT_H
#define WBRE_RGL_RENDER_CONTEXT_H

class rglRender_context
{
  public:
    ~rglRender_context();
    void cleanup();

  private:
    char pad_a_[0x20];  // 0x00
    void *m_at_0x20;    // 0x20
    char pad_b_[0x200]; // 0x28
    void *m_at_0x228;   // 0x228
    char pad_c_[0x28];  // 0x230
    void *m_at_0x258;   // 0x258
    char pad_d_[0x18];  // 0x260
    void *m_at_0x278;   // 0x278
};

#endif
