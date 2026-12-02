// CMyD3DApplication: the game's D3D application subclass.
#include "../../include/my_d3d_app.h"

bool directx_thread_step_inner(void *);
void process_all_directx_calls(bool &);
extern neosmart::neosmart_event_t_ *hEvent_directxcopy_end;

// WBRE_WIP _ZN17CMyD3DApplicationD0Ev: destructor requires member layout
// WBRE_WIP _ZN17CMyD3DApplicationD1Ev: destructor requires member layout
// WBRE_WIP _ZN17CMyD3DApplicationD2Ev: destructor requires member layout

CMyD3DApplication application;

void CMyD3DApplication::launch_game() {}

int CMyD3DApplication::FindBestFullscreenMode(bool, bool)
{
    return 1;
}

void CMyD3DApplication::update_graphic_settings()
{
    CD3DApplication::Cleanup3DEnvironment();
    CD3DApplication::Initialize3DEnvironment();
}

bool CMyD3DApplication::FinalCleanup()
{
    app.FinalCleanup();
    return false;
}

bool CMyD3DApplication::OneTimeSceneInit()
{
    app.OneTimeSceneInit();
    return false;
}

bool CMyD3DApplication::Render()
{
    neosmart::SetEvent(hEvent_directx);
    return false;
}

void refresh_video_memory_Imp()
{
    application.InvalidateDeviceObjects_Imp();
    application.RestoreDeviceObjects_Imp();
}

void directx_thread_step(void *param)
{
    if (!directx_thread_step_inner(param))
        neosmart::SetEvent(hEvent_directxcopy_end);
    bool done = false;
    process_all_directx_calls(done);
}
