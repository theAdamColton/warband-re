#ifndef WBRE_MY_D3D_APP_H
#define WBRE_MY_D3D_APP_H

#include "application.h"
#include "d3d_app.h"

namespace neosmart
{
struct neosmart_event_t_;
int SetEvent(neosmart_event_t_ *);
} // namespace neosmart

extern Application app;
extern neosmart::neosmart_event_t_ *hEvent_directx;

class CMyD3DApplication : public CD3DApplication
{
  public:
    int FindBestFullscreenMode(bool, bool);
    bool OneTimeSceneInit();
    bool Render();
    bool FinalCleanup();
    void launch_game();
    void update_graphic_settings();
    bool InvalidateDeviceObjects_Imp();
    bool RestoreDeviceObjects_Imp();
};

#endif
