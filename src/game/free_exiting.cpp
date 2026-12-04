// Shutdown path that frees on-demand texture data buffers.

#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_resource_manager.h"

extern rglCritical_section texture_load_critical_section;
extern rglCritical_section texture_create_critical_section;

// WBRE_EQUIV _Z16directly_exitingv: GCC 5.4 picks the opposite cmp operand
// order / branch polarity on the two vector loop back edges (cmp i, size; jb
// vs cmp size, i; ja); identical jump targets, behaviourally equivalent.
void directly_exiting()
{
    if (rgl_config.use_ondemand_textures() && rgl_config.m_at_0xb0 != 0)
    {
        texture_load_critical_section.enter(true);
        for (unsigned long i = 0; i < rgl_rm.m_at_0x778.size(); ++i)
        {
            char *texture = (char *)rgl_rm.m_at_0x778[i];
            void *data = *(void **)(texture + 0xa0);
            if (data != 0)
            {
                delete[] (char *)data;
                *(void **)(texture + 0xa0) = 0;
            }
        }
        rgl_rm.m_at_0x778.clear();
        if (rgl_config.m_at_0xb0 != 0)
        {
            texture_load_critical_section.leave(true);
            if (rgl_config.m_at_0xb0 != 0)
                texture_create_critical_section.enter(true);
        }
        for (unsigned long i = 0; i < rgl_rm.m_at_0x790.size(); ++i)
        {
            char *texture = (char *)rgl_rm.m_at_0x790[i];
            void *data = *(void **)(texture + 0xa0);
            if (data != 0)
            {
                delete[] (char *)data;
                *(void **)(texture + 0xa0) = 0;
            }
        }
        rgl_rm.m_at_0x790.clear();
        if (rgl_config.m_at_0xb0 != 0)
            texture_create_critical_section.leave(true);
    }
    directx_buffer_cs.enter(true);
}