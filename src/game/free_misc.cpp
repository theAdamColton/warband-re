// Free functions: miscellaneous game helpers.

#include <assert.h>
#include <string.h>
#include <vector>

#include <ctime>

#include "../../include/game_screen.h"
#include "../../include/game_window.h"
#include "../../include/rgl_math.h"
#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_vec.h"
#include "../rgl/rgl_postfx_params.h"
#include "../rgl/rgl_render_context.h"
#include "../rgl/rgl_renderer.h"
#include "note.h"

extern rglString mod_dir;
extern void directx_thread_step(void *param);

namespace neosmart
{
struct neosmart_event_t_;
int SetEvent(neosmart_event_t_ *);
} // namespace neosmart

extern neosmart::neosmart_event_t_ *hEvent_directx;

// --- get_hk_vec ---

typedef float hkFloat4 __attribute__((vector_size(16)));

struct hkVector4f
{
    union
    {
        float v[4];
        hkFloat4 q;
    };
    char extra;
};

// WBRE_EQUIV _Z10get_hk_vecRK7rglVec3: only the scheduling order of the independent 1.0f constant load and v.z load differs (target loads z first); the packed SSE result is identical.
hkVector4f get_hk_vec(const rglVec3 &v)
{
    hkVector4f result;
    result.q = hkFloat4{v.x, v.y, v.z, 1.0f};
    return result;
}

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

void delete_game_windows()
{
    Game_window **window = game_screen.m_windows;
    Game_window **end = window + 0x100 / sizeof(Game_window *);
    do
    {
        if (*window)
        {
            delete *window;
            *window = 0;
        }
        ++window;
    } while (window != end);
}

// --- DXUtil_Timer_Init ---

extern "C" unsigned long long SDL_GetPerformanceFrequency();

int dx_timer_initialized;
unsigned long long dx_timer_frequency;
int dx_timer_valid;

void DXUtil_Timer_Init()
{
    if (dx_timer_initialized == 0)
    {
        dx_timer_initialized = 1;
        dx_timer_valid = 1;
        dx_timer_frequency = SDL_GetPerformanceFrequency();
    }
}

// --- finish_directx_calls_Imp ---

void finish_directx_calls_Imp()
{
    bool done = false;
    directx_thread_step(&done);
}

// --- finish_directx_calls / initialize_dx_effect ---

void finish_directx_calls()
{
    using_call_vectors_cs.enter(true);
    struct guard
    {
        ~guard()
        {
            using_call_vectors_cs.leave(true);
        }
    } g;
    {
        directx_thread_call call;
        call.code = 0x17;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
}

int initialize_dx_effect()
{
    using_call_vectors_cs.enter(true);
    struct guard
    {
        ~guard()
        {
            using_call_vectors_cs.leave(true);
        }
    } g;
    {
        directx_thread_call call;
        call.code = 3;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
    return 0;
}

// --- get_input_rt_from_node ---

class rglTexture;

rglTexture *get_input_rt_from_node(const rglRender_context *ctx, const rglRender_postFX_Node *node, int index)
{
    int input = ((const int *)((const char *)node + 0xac))[index];
    if (input == -2)
        return 0;
    if (input == -1)
        return ctx->m_rt_0x00;
    if (input == -3)
        return ctx->m_rt_0x08;
    void **arr = (void **)(*(void **)((const char *)ctx + 0x20));
    void *val = arr[input];
    return (rglTexture *)*(void **)val;
}

// --- mod_direct ---

static char mod_direct_buf[0x100];

char *mod_direct(const char *arg)
{
    mod_direct_buf[0] = 0;
    strncpy(mod_direct_buf, mod_dir.char_p(), 0xff);
    strncat(mod_direct_buf, arg, 0xff);
    return mod_direct_buf;
}

// --- post_message_to_screen ---

void post_message_to_screen(const rglString &text, const int &color)
{
    rgl_window_manager.post_message_line(text, color, false);
}

// --- SteamWorkshopItem / get_workshop_items ---

struct SteamWorkshopItem
{
    int a;
    int b;
};

std::vector<SteamWorkshopItem> *get_workshop_items()
{
    static std::vector<SteamWorkshopItem> v;
    return &v;
}

// --- get_move_look_angle_dif ---

// WBRE_EQUIV _Z23get_move_look_angle_difRK7rglVec2S1_: only differs in the
// scheduling order of the two independent constant loads (xmm0/xmm1) in the
// zero-length branch; every other byte matches.
float get_move_look_angle_dif(const rglVec2 &move_dir, const rglVec2 &look_dir)
{
    float dot = move_dir.x * look_dir.x + move_dir.y * look_dir.y;
    float cross = look_dir.x * move_dir.y - look_dir.y * move_dir.x;
    float len = sqrtf(cross * cross + dot * dot);
    float y, x;
    if (len > 0.0f)
    {
        y = -(cross / len);
        x = dot / len;
    }
    else
    {
        y = -0.0f;
        x = 1.0f;
    }
    return atan2f(y, x);
}

// --- wait_directx_operations ---

void wait_directx_operations()
{
    using_call_vectors_cs.enter(true);
    {
        // The target's landing pad is a bare cleanup region (rglString dtor +
        // leave + _Unwind_Resume), so the cs is released by a scope guard.
        struct guard
        {
            ~guard()
            {
                using_call_vectors_cs.leave(true);
            }
        } g;
        directx_thread_call call;
        call.code = 0x1a;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
    neosmart::SetEvent(hEvent_directx);
    bool hold = directx_buffer_cs.is_hold();
    if (hold)
        directx_buffer_cs.leave(true);
    for (;;)
    {
        using_call_vectors_cs.enter(true);
        if ((int)directx_calls.size() == 0)
            break;
        using_call_vectors_cs.leave(true);
        struct timespec ts;
        ts.tv_sec = 0;
        ts.tv_nsec = 10000000;
        nanosleep(&ts, 0);
    }
    using_call_vectors_cs.leave(true);
    if (hold)
        directx_buffer_cs.enter(true);
}
