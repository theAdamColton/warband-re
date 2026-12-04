// On-demand texture loader worker thread.

#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_resource_manager.h"

namespace neosmart
{
struct neosmart_event_t_;
int WaitForEvent(neosmart_event_t_ *, unsigned long);
} // namespace neosmart

extern bool keep_threads;
extern neosmart::neosmart_event_t_ *hEvent_texture_load_start;
extern rglCritical_section texture_load_critical_section;

int on_demand_texture_loader(void *)
{
    while (keep_threads)
    {
        neosmart::WaitForEvent(hEvent_texture_load_start, 0xffffffff);
        if (rgl_config.m_at_0xb0)
            texture_load_critical_section.enter(true);
        if (rgl_rm.m_at_0x778.size() > 0)
            rgl_rm.texture_loader_step();
        if (rgl_config.m_at_0xb0)
            texture_load_critical_section.leave(true);
    }
    return 0;
}