// DirectX worker thread.

#include "../rgl/rgl_gl_common.h"

namespace neosmart
{
struct neosmart_event_t_;
int WaitForEvent(neosmart_event_t_ *, unsigned long);
int ResetEvent(neosmart_event_t_ *);
int SetEvent(neosmart_event_t_ *);
} // namespace neosmart

extern unsigned int directx_thread_id;
extern bool keep_threads;
extern neosmart::neosmart_event_t_ *hEvent_directx;
extern neosmart::neosmart_event_t_ *hEvent_directx_end;
extern void directx_thread_step(void *param);

unsigned int directx_thread(void *)
{
    directx_thread_id = rgl_get_thread_id();
    while (keep_threads)
    {
        neosmart::WaitForEvent(hEvent_directx, 0xffffffff);
        neosmart::ResetEvent(hEvent_directx);
        neosmart::ResetEvent(hEvent_directx_end);
        directx_cs.enter(true);
        {
            // The target's landing pad is a bare cleanup region (leave +
            // _Unwind_Resume), so the cs is released by a scope guard.
            struct guard
            {
                ~guard()
                {
                    directx_cs.leave(true);
                }
            } g;
            directx_thread_step(0);
        }
        neosmart::SetEvent(hEvent_directx_end);
    }
    return 0;
}