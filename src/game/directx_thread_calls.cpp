// DirectX-thread call queue processing (the deferred D3D->GL bridge).
#include "../rgl/rgl_gl_common.h"

void process_directx_call(const directx_thread_call &, bool &);

void process_all_directx_calls(bool &done)
{
    directx_thread_call call;
    while (true)
    {
        using_call_vectors_cs.enter(true);
        {
            struct guard
            {
                ~guard()
                {
                    using_call_vectors_cs.leave(true);
                }
            } g;
            if ((unsigned)directx_calls.size() == 0)
                break;
            call = directx_calls[0];
            directx_calls.erase(directx_calls.begin());
        }
        process_directx_call(call, done);
    }
}