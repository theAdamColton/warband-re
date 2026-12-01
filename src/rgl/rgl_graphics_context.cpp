// Reconstructed rglGraphics_context member functions.
//
// The delete_*() setters are not reconstructed: the target emits them in C++11
// mode (they call std::vector<directx_thread_call>::emplace_back), which the
// gnu++98 match build cannot reproduce.

#include "rgl_graphics_context.h"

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

void rglGraphics_context::update_supported_pure_msaa_array()
{
    _D3DFORMAT f = (_D3DFORMAT)0x4d;
    bool b = false;
    m_pure_msaa = m_pure_msaa_src;
    application_get_settings(&b, &f);
}
