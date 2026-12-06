#ifndef WBRE_D3D_APP_H
#define WBRE_D3D_APP_H

#include "../src/rgl/rgl_gl_common.h"

struct D3DCAPS9;

class CD3DApplication
{
  public:
    CD3DApplication();
    virtual int FindBestWindowedMode(bool, bool);
    virtual void UpdateStats();
    virtual bool ConfirmDevice(D3DCAPS9 *, unsigned int, _D3DFORMAT, _D3DFORMAT)
    {
        return false;
    }
    virtual bool OneTimeSceneInit()
    {
        return false;
    }
    virtual bool InitDeviceObjects()
    {
        return false;
    }
    virtual bool RestoreDeviceObjects()
    {
        return false;
    }
    // int, not bool: the target moves the whole eax of this virtual call into the
    // return register (a bool return would be truncated to al).
    virtual int RestoreDeviceObjects_Imp()
    {
        return 0;
    }
    virtual bool FrameMove()
    {
        return false;
    }
    virtual bool Render()
    {
        return false;
    }
    virtual bool InvalidateDeviceObjects()
    {
        return false;
    }
    virtual bool InvalidateDeviceObjects_Imp()
    {
        return false;
    }
    virtual bool DeleteDeviceObjects()
    {
        return false;
    }
    virtual bool FinalCleanup()
    {
        return false;
    }
    virtual bool Create1(void *);
    virtual bool Create2(void *);
    virtual int Run();
    virtual void Pause(bool);
    virtual ~CD3DApplication() {}

    int Render3DEnvironment();
    int Reset3DEnvironment();
    void Cleanup3DEnvironment();
    int Initialize3DEnvironment();
    bool Initialize3DEnvironment_Imp();
    bool ForceWindowed();
    bool UserSelectNewDevice();
    unsigned int DisplayErrorMsg(unsigned int, unsigned int);
    void HandlePossibleSizeChange();
    void BuildPresentParamsFromSettings();
    void adjust_msaa_for_change();
    void release_d3d();
    bool ChooseInitialD3DSettings();
    bool HandlePossibleSizeChange_Imp();
    bool ToggleFullscreen();

  protected:
    char _pad_08[4]; // 0x08

  public:
    int m_0c; // 0x0c

  protected:
    char _pad_10[1];           // 0x10
    bool m_bQuit;              // 0x11 set by SDL_QUIT
    float m_fMinFrameTime;     // 0x14 frame limiter
    int m_18;                  // 0x18
    bool b_1c;                 // 0x1c
    bool b_1d;                 // 0x1d
    bool m_bMinimized;         // 0x1e
    char _pad_1f[2];           // 0x1f
    bool b_21;                 // 0x21
    bool b_22;                 // 0x22
    bool m_bFrameMoving;       // 0x23
    bool m_bSingleStep;        // 0x24
    double m_fTime;            // 0x28
    double m_fElapsedTime;     // 0x30
    float m_38;                // 0x38
    char _pad_3c[0x96 - 0x3c]; // 0x3c
    char m_strFrameStats[90];  // 0x96 frame-stats string

  protected:
    int m_f0; // 0xf0
    int m_f4; // 0xf4

  private:
    char _pad_f8[1]; // 0xf8
    char _pad_f9[1]; // 0xf9
    char _pad_fa[6]; // 0xfa
};

#endif
