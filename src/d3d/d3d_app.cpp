// Warband's D3D9-on-OpenGL layer (CD3DApplication etc.).
#include "../../include/d3d_app.h"

enum _D3DMULTISAMPLE_TYPE
{
    D3DMULTISAMPLE_NONE = 0,
    D3DMULTISAMPLE_NONMASKABLE = 1,
    D3DMULTISAMPLE_2_SAMPLES = 2,
    D3DMULTISAMPLE_3_SAMPLES = 3,
    D3DMULTISAMPLE_4_SAMPLES = 4,
    D3DMULTISAMPLE_5_SAMPLES = 5,
    D3DMULTISAMPLE_6_SAMPLES = 6,
    D3DMULTISAMPLE_7_SAMPLES = 7,
    D3DMULTISAMPLE_8_SAMPLES = 8,
    D3DMULTISAMPLE_9_SAMPLES = 9,
    D3DMULTISAMPLE_10_SAMPLES = 10,
    D3DMULTISAMPLE_11_SAMPLES = 11,
    D3DMULTISAMPLE_12_SAMPLES = 12,
    D3DMULTISAMPLE_13_SAMPLES = 13,
    D3DMULTISAMPLE_14_SAMPLES = 14,
    D3DMULTISAMPLE_15_SAMPLES = 15,
    D3DMULTISAMPLE_16_SAMPLES = 16,
    D3DMULTISAMPLE_FORCE_DWORD = 0x7fffffff
};

#define CASE(x)                                                                                              \
    case x:                                                                                                  \
        return #x

const char *MultisampleTypeToString(_D3DMULTISAMPLE_TYPE type)
{
    switch (type)
    {
        CASE(D3DMULTISAMPLE_NONE);
        CASE(D3DMULTISAMPLE_NONMASKABLE);
        CASE(D3DMULTISAMPLE_2_SAMPLES);
        CASE(D3DMULTISAMPLE_3_SAMPLES);
        CASE(D3DMULTISAMPLE_4_SAMPLES);
        CASE(D3DMULTISAMPLE_5_SAMPLES);
        CASE(D3DMULTISAMPLE_6_SAMPLES);
        CASE(D3DMULTISAMPLE_7_SAMPLES);
        CASE(D3DMULTISAMPLE_8_SAMPLES);
        CASE(D3DMULTISAMPLE_9_SAMPLES);
        CASE(D3DMULTISAMPLE_10_SAMPLES);
        CASE(D3DMULTISAMPLE_11_SAMPLES);
        CASE(D3DMULTISAMPLE_12_SAMPLES);
        CASE(D3DMULTISAMPLE_13_SAMPLES);
        CASE(D3DMULTISAMPLE_14_SAMPLES);
        CASE(D3DMULTISAMPLE_15_SAMPLES);
        CASE(D3DMULTISAMPLE_16_SAMPLES);
    default:
        return "Unknown Multisample Type";
    }
}

double DXUtil_Timer(int);

bool CD3DApplication::UserSelectNewDevice()
{
    return false;
}

unsigned int CD3DApplication::DisplayErrorMsg(unsigned int a, unsigned int)
{
    return a;
}

void CD3DApplication::HandlePossibleSizeChange() {}

void CD3DApplication::BuildPresentParamsFromSettings() {}

void CD3DApplication::adjust_msaa_for_change() {}

void CD3DApplication::release_d3d() {}

bool CD3DApplication::Create1(void *)
{
    return false;
}

bool CD3DApplication::Create2(void *)
{
    DXUtil_Timer(1);
    OneTimeSceneInit();
    Initialize3DEnvironment();
    Pause(false);
    return false;
}

bool CD3DApplication::ChooseInitialD3DSettings()
{
    return false;
}

bool CD3DApplication::HandlePossibleSizeChange_Imp()
{
    return false;
}

bool CD3DApplication::ToggleFullscreen()
{
    return false;
}

int CD3DApplication::FindBestWindowedMode(bool, bool)
{
    return 1;
}

bool CD3DApplication::ForceWindowed()
{
    if (b_1c)
        return false;
    b_1c = true;
    Pause(true);
    Cleanup3DEnvironment();
    Initialize3DEnvironment();
    Pause(false);
    return false;
}

bool CD3DApplication::Initialize3DEnvironment_Imp()
{
    InitDeviceObjects();
    b_21 = true;
    RestoreDeviceObjects();
    b_22 = true;
    return false;
}
