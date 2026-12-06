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

// WBRE_EQUIV _ZN17CMyD3DApplicationD0Ev: identical destruction order/control flow (destroy the vector
// elements, free the begin buffer, destroy the 4096-entry glyph cache descending, free the font); GCC 5.4
// allocates differently: the target keeps the loop2 base in rbp (read-only) with the cursor copied to rbx
// and a 5-push frame, ours decrements START in place with a smaller frame
// WBRE_EQUIV _ZN17CMyD3DApplicationD1Ev: same body as D0Ev (complete-object destructor); identical
// semantics/control flow, GCC 5.4 loop register allocation and frame layout differ (bytes differ, behavior identical)
// WBRE_EQUIV _ZN17CMyD3DApplicationD2Ev: base-object destructor, alias of D1Ev; identical semantics, GCC 5.4 codegen differs

class CMyD3DApplication : public CD3DApplication
{
  public:
    CMyD3DApplication();
    ~CMyD3DApplication()
    {
        CD3DFont *font = m_100;
        if (font != nullptr)
        {
            char *item = (char *)font->_a8008;
            char *end = (char *)font->_a8010;
            while (item != end)
            {
                ((rglString *)(item + 0x18))->~rglString();
                item += 0xc0;
            }
            if (font->_a8008 != 0)
                operator delete((void *)font->_a8008);
            char *p = (char *)font + 0xa8008;
            char *stop = (char *)font + 0x08;
            do
            {
                p -= 0xa8;
                ((rglString *)p)->~rglString();
            } while (stop != p);
            operator delete((void *)font);
        }
    }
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
