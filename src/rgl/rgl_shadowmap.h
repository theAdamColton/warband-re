// Reconstructed rglShadowmap: a render-context owner that embeds an
// rglRender_context at offset 0x20 (a trivial 0x20-byte prefix precedes it) plus
// a back-reference to its scene at 0x340. The destructor marks the embedded
// context's m_flag so its cleanup() is a no-op, then lets the embedded context's
// destructor run (tail-called, adjusting this by 0x20). Defined inline (weak) to
// match the target's weak binding.

#ifndef WBRE_RGL_SHADOWMAP_H
#define WBRE_RGL_SHADOWMAP_H

#include "rgl_render_context.h"
#include "rgl_scene.h"

class rglScene;

class rglShadowmap
{
  public:
    inline ~rglShadowmap()
    {
        m_rc.m_flag = 1;
    }

    // World-space shadow coordinates: center of the scene's bounding box, that
    // center in the shadow frame's parent space, and the box extents.
    // WBRE_EQUIV _ZN12rglShadowmap19setup_shadow_coordsEv: same center/size/frame math (identical values and offsets); differs only in SSE instruction scheduling of the independent z/y loads+muls (target loads min.z into xmm0 first, ours min.y first)
    inline void setup_shadow_coords()
    {
        m_scene->bb_center = (m_scene->bb_min + m_scene->bb_max) * 0.5f;
        m_scene->bb_center_parent = m_scene->shadow_frame.transform_to_parent(m_scene->bb_center);
        m_scene->bb_size = m_scene->bb_max - m_scene->bb_min;
    }

  private:
    char pad0_[0x20];       // 0x00
    rglRender_context m_rc; // 0x20 (ends at 0x340)
    rglScene *m_scene;      // 0x340
};

#endif
