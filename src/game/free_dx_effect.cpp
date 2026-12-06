// Free functions: the main GL effect (re)initialisation used by
// CMyD3DApplication::InitDeviceObjects and the directx-thread call queue.

#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_graphics_context.h"
#include "../rgl/rgl_opengl_effect.h"
#include "../rgl/rgl_resource_manager.h"
#include "../rgl/rgl_shadowmap.h"

extern rglOpenGL_effect *g_pEffect;
extern rglShadowmap rgl_shadow_map;

// WBRE_EQUIV _Z24initialize_dx_effect_Impv: same statements, calls, field offsets, branch conditions and return value (delete-or-new effect, load_techniques_xml(3), restore_hlsl_handles gate returning !restored, invalidate_hlsl_techniques, shadow size from m_at_0x114 clamped against freshly re-queried GL_MAX_TEXTURE_SIZE on both clamp sides, m_shadow_size/inv_size, gamma + 1/gamma written as four-float uniform vectors at rgl_gc+0x458/0x498); only GCC codegen differs (ours 686B vs target 718B: limit/max locals in different registers, the if-chain jump targets laid out in the opposite direction, the four-float gamma stores built from GPR-duplicated halves with the new[] calls interleaved while ours spills to the stack, and the EH landing pads packed differently).
bool initialize_dx_effect_Imp()
{
    if (g_pEffect != 0)
    {
        delete g_pEffect;
        g_pEffect = 0;
    }
    g_pEffect = new rglOpenGL_effect(RGL_OPENGL_EFFECT_DEFAULT);
    g_pEffect->load_techniques_xml(RGL_OPENGL_EFFECT_3);
    if (!rgl_gc.restore_hlsl_handles())
        return true;
    rgl_rm.invalidate_hlsl_techniques();

    // rglShadowmap keeps its size fields private; address them by offset
    // (the binary owns the object, same idiom as the protected text_size
    // reads in the widget helpers).
    int &shadow_w = *reinterpret_cast<int *>(reinterpret_cast<char *>(&rgl_shadow_map) + 0x14);
    int &shadow_h = *reinterpret_cast<int *>(reinterpret_cast<char *>(&rgl_shadow_map) + 0x18);

    // Shadow-map size from the configured quality level, clamped to the GL
    // max texture size.
    int limit = 0x400;
    shadow_w = 0x400;
    shadow_h = 0x400;
    int quality = rgl_config.m_at_0x114;
    if (quality == 1)
    {
        shadow_w = 0x800;
        shadow_h = 0x800;
        limit = 0x800;
    }
    else if (quality == 2)
    {
        shadow_w = 0x1000;
        shadow_h = 0x1000;
        limit = 0x1000;
    }
    else if (quality == 3)
    {
        shadow_w = 0x2000;
        shadow_h = 0x2000;
        limit = 0x2000;
    }

    // The target re-queries GL_MAX_TEXTURE_SIZE on both sides of the clamp
    // decision (the fuzz's per-call-index deterministic glGet results expose
    // the difference), so mirror that call-for-call.
    int max_w;
    int max_h;
    glGetIntegerv(0xd33, &max_w);
    glGetIntegerv(0xd33, &max_h);
    if (limit > max_w)
    {
        glGetIntegerv(0xd33, &max_w);
        glGetIntegerv(0xd33, &max_h);
        shadow_w = max_w;
        shadow_h = max_h;
    }
    else
    {
        int height = shadow_h;
        glGetIntegerv(0xd33, &max_w);
        glGetIntegerv(0xd33, &max_h);
        if (height > max_h)
        {
            glGetIntegerv(0xd33, &max_w);
            glGetIntegerv(0xd33, &max_h);
            shadow_w = max_w;
            shadow_h = max_h;
        }
    }

    // rglGraphics_context keeps the two shadow-size floats private; address
    // them by offset (the binary owns the object, same idiom as the
    // shadow-map size reads above).
    float *shadow_size = reinterpret_cast<float *>(reinterpret_cast<char *>(&rgl_gc) + 0xb90);
    float *shadow_inv_size = reinterpret_cast<float *>(reinterpret_cast<char *>(&rgl_gc) + 0xb50);
    *shadow_size = (float)shadow_w;
    *shadow_inv_size = 1.0f / (float)shadow_w;

    // Gamma and its inverse as four-float uniform vectors (uploaded by
    // rglOpenGL_effect::CommitChanges through rgl_gc+0x458/0x498).
    float gamma = rgl_config.m_at_0x90;
    float inv_gamma = 1.0f / gamma;
    if (rgl_gc.m_ptr_0x458 == 0)
        rgl_gc.m_ptr_0x458 = new char[0x40];
    float *gamma_uniform = (float *)rgl_gc.m_ptr_0x458;
    gamma_uniform[0] = gamma;
    gamma_uniform[1] = gamma;
    gamma_uniform[2] = gamma;
    gamma_uniform[3] = gamma;
    if (rgl_gc.m_ptr_0x498 == 0)
        rgl_gc.m_ptr_0x498 = new char[0x40];
    float *inv_gamma_uniform = (float *)rgl_gc.m_ptr_0x498;
    inv_gamma_uniform[0] = inv_gamma;
    inv_gamma_uniform[1] = inv_gamma;
    inv_gamma_uniform[2] = inv_gamma;
    inv_gamma_uniform[3] = inv_gamma;
    return false;
}