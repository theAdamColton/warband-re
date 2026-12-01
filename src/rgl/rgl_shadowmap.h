// Reconstructed rglShadowmap: a render-context owner that embeds an
// rglRender_context at offset 0x20 (a trivial 0x20-byte prefix precedes it) plus
// a back-reference to its scene at 0x340. The destructor marks the embedded
// context's m_flag so its cleanup() is a no-op, then lets the embedded context's
// destructor run (tail-called, adjusting this by 0x20). Defined inline (weak) to
// match the target's weak binding.

#ifndef WBRE_RGL_SHADOWMAP_H
#define WBRE_RGL_SHADOWMAP_H

#include "rgl_render_context.h"

class rglScene;

class rglShadowmap
{
  public:
    inline ~rglShadowmap()
    {
        m_rc.m_flag = 1;
    }

  private:
    char pad0_[0x20];       // 0x00
    rglRender_context m_rc; // 0x20
    char pad1_[0x80];       // 0xa0
    rglScene *m_scene;      // 0x340
};

#endif
