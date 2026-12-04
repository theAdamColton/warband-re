// Tableau manager deferred callback: run the tableau update inline on the
// DirectX thread, or queue it as a directx_thread_call otherwise.

#include <utility>
#include <vector>

#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_string.h"

extern unsigned int directx_thread_id;

class rglMaterial;
void tableau_manager_callback_Imp(rglMaterial *);

void tableau_manager_callback(rglMaterial *material)
{
    if (rgl_get_thread_id() == directx_thread_id)
    {
        tableau_manager_callback_Imp(material);
        return;
    }
    using_call_vectors_cs.enter(true);
    {
        struct guard
        {
            ~guard()
            {
                using_call_vectors_cs.leave(true);
            }
        } g;
        directx_thread_call call;
        call.code = 25;
        if (material)
            call.target = material;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
    wait_directx_operations();
}