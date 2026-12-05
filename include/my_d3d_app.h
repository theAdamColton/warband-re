#ifndef WBRE_MY_D3D_APP_H
#define WBRE_MY_D3D_APP_H

#include "application.h"
#include "d3d_app.h"
#include "d3d_font.h"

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
    CMyD3DApplication();
    int FindBestFullscreenMode(bool, bool);
    bool OneTimeSceneInit();
    bool InitDeviceObjects();
    bool FrameMove();
    bool Render();
    bool FinalCleanup();
    bool InvalidateDeviceObjects();
    bool RestoreDeviceObjects();
    bool InvalidateDeviceObjects_Imp();
    bool RestoreDeviceObjects_Imp();
    bool DeleteDeviceObjects();
    void launch_game();
    void update_graphic_settings();
    void update_screen_info();

  private:
    CD3DFont *m_100; // 0x100
};

#endif
