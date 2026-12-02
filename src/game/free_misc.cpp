// Free functions: miscellaneous game helpers.

#include <assert.h>

extern "C"
{
    unsigned long long SDL_GetPerformanceFrequency();
}

#include "../../include/game_window.h"
#include "../../include/rgl_math.h"
#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_postfx_params.h"

// --- get_hk_vec ---

struct hkVector4f
{
    float x;
    float y;
    float z;
    float w;
};

hkVector4f get_hk_vec(const rglVec3 &v);

// --- move_speed_map ---

float move_speed_map(float a, float b)
{
    return a * (1.5f - (1.0f - b) * a) / 1.5f;
}

// --- failedAssert ---

void failedAssert(const char *file, unsigned int line, const char *msg)
{
    rgl_get_thread_id();
    if (!msg)
        __assert_fail("statement", "/home/taleworlds/Develop/MBExp/rgl/rglUtil.cpp", 337,
                      "void failedAssert(const char*, unsigned int, const char*)");
}

// --- postfx_different ---

static bool postfx_compare_full(const rglPostFX_params &a, const rglPostFX_params &b);

bool postfx_different(const rglPostFX_params *a, const rglPostFX_params *b)
{
    if (a->m_98 != b->m_98)
        return true;
    if (a->m_9c != b->m_9c)
        return true;
    return postfx_compare_full(*a, *b);
}

// --- delete_game_windows ---

void delete_game_windows();

// --- DXUtil_Timer_Init ---

void DXUtil_Timer_Init();
