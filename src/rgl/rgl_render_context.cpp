// Reconstructed rglRender_context member functions.

#include "rgl_render_context.h"

rglRender_context::~rglRender_context()
{
    cleanup();
    if (m_at_0x278)
        ::operator delete(m_at_0x278);
    if (m_at_0x258)
        ::operator delete(m_at_0x258);
    if (m_at_0x228)
        ::operator delete(m_at_0x228);
    if (m_at_0x20)
        ::operator delete(m_at_0x20);
}
