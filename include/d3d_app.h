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
    virtual ~CD3DApplication() {}
    virtual bool ConfirmDevice(D3DCAPS9 *, unsigned int, _D3DFORMAT, _D3DFORMAT)
    {
        return false;
    }
    virtual bool Create1(void *);
    void HandlePossibleSizeChange();
    void BuildPresentParamsFromSettings();
    void adjust_msaa_for_change();
    void release_d3d();
    bool ChooseInitialD3DSettings();
    bool HandlePossibleSizeChange_Imp();
    bool ToggleFullscreen();
    int FindBestWindowedMode(bool, bool);
};

#endif
