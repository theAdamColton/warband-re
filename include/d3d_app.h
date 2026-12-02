#ifndef WBRE_D3D_APP_H
#define WBRE_D3D_APP_H

struct D3DCAPS9;

enum _D3DFORMAT
{
    _D3DFMT_none = 0
};

class CD3DApplication
{
  public:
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
    virtual bool RestoreDeviceObjects_Imp()
    {
        return false;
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
    virtual void Run();
    virtual void Pause(bool);
    virtual ~CD3DApplication() {}

    void Cleanup3DEnvironment();
    void Initialize3DEnvironment();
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

  private:
    char _pad_08[20];
    bool b_1c;
    bool b_1d;
    char _pad_1e[3];
    bool b_21;
    bool b_22;
    bool b_23;
};

#endif
