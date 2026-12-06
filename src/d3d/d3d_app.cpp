// Warband's D3D9-on-OpenGL layer (CD3DApplication etc.).
#include "../../include/d3d_app.h"
#include "../../include/multiplayer_data.h"
#include "../../include/rgl_window_manager.h"
#include "../../include/basic_game.h"
#include "../../include/game_screen.h"
#include "../../include/game_window.h"
#include "../../include/multiplayer_data.h"
#include "../rgl/rgl_resource_manager.h"
#include "../rgl/rgl_io.h"
#include "../rgl/rgl_keys.h"
#include "../rgl/rgl_graphics_context.h"
#include "../rgl/rgl_renderer.h"

// The target calls the out-of-line weak instantiation of emplace_back.
extern template void
std::vector<directx_thread_call>::emplace_back<directx_thread_call>(directx_thread_call &&);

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

enum TIMER_COMMAND
{
    TIMER_RESET,
    TIMER_START,
    TIMER_STOP,
    TIMER_ADVANCE,
    TIMER_GETABSOLUTETIME,
    TIMER_GETAPPTIME,
    TIMER_GETELAPSEDTIME
};

double DXUtil_Timer(TIMER_COMMAND);
void DXUtil_Timer_Init();
void finish_directx_calls();
void set_rgl_need_to_reset_device(bool);

namespace neosmart
{
struct neosmart_event_t_;
int WaitForEvent(neosmart_event_t_ *, unsigned long);
int ResetEvent(neosmart_event_t_ *);
int SetEvent(neosmart_event_t_ *);
} // namespace neosmart

extern neosmart::neosmart_event_t_ *hEvent_directxcopy_end;
extern neosmart::neosmart_event_t_ *hEvent_directx;
extern rglCritical_section directx_buffer_cs;
extern rglIO_text_stream rgl_debug;
extern rglIO_text_stream rgl_debug_dx_copy;
extern float rgl_debug_vector[4];
extern int change_fullscreen_size_requested;
extern int last_key_pressed;
void change_fullscreen_size();
void apply_shader_parameters_from_scripts_main_thread();

// Minimal SDL2 event view: the fields the main loop reads.
union SDL_Event
{
    unsigned int type;
    struct
    {
        unsigned int type, timestamp, windowID;
        unsigned char event;
    } window;
    struct
    {
        unsigned int type, timestamp, windowID;
        unsigned char state, repeat, padding2, padding3;
        int scancode;
    } key;
    struct
    {
        unsigned int type, timestamp, windowID;
        char text[32];
    } text;
    struct
    {
        unsigned int type, timestamp, windowID, which;
        int x, y;
    } wheel;
    unsigned char padding[56];
};

extern "C" int SDL_PollEvent(SDL_Event *);

namespace
{
struct Critical_section_lock
{
    rglCritical_section &cs;
    Critical_section_lock(rglCritical_section &c) : cs(c)
    {
        cs.enter(true);
    }
    ~Critical_section_lock()
    {
        cs.leave(true);
    }
};
} // namespace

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
    DXUtil_Timer(TIMER_START);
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

int CD3DApplication::Initialize3DEnvironment()
{
    {
        Critical_section_lock lock(using_call_vectors_cs);
        directx_thread_call call;
        call.code = 2;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
    wait_directx_operations();
    return 0;
}

bool CD3DApplication::Initialize3DEnvironment_Imp()
{
    InitDeviceObjects();
    b_21 = true;
    RestoreDeviceObjects();
    b_22 = true;
    return false;
}

// WBRE_EQUIV _ZN15CD3DApplication19Render3DEnvironmentEv: fails fuzz --runs 1500 --seed 0x3c6ef372fe94f82a (run #654): stop mismatch: target=pages vs ours=steps; was EQUIV: 3 bytes off; same instruction stream except
// ctx/index registers swapped in the inlined end_frame callback loop (r12/rbp), one redundant this-reload
// before the m_bSingleStep test, and cold-block order (FrameMove devirt fallback, __stack_chk_fail)
int CD3DApplication::Render3DEnvironment()
{
    if (neosmart::WaitForEvent(hEvent_directxcopy_end, 5000) == 110)
    {
        wait_directx_operations();
        neosmart::WaitForEvent(hEvent_directxcopy_end, 5000);
    }
    apply_shader_parameters_from_scripts_main_thread();
    if (change_fullscreen_size_requested)
        change_fullscreen_size();
    neosmart::ResetEvent(hEvent_directxcopy_end);
    directx_buffer_cs.enter(true);

    double fAppTime = DXUtil_Timer(TIMER_GETAPPTIME);
    double fElapsedAppTime = DXUtil_Timer(TIMER_GETELAPSEDTIME);
    if (fElapsedAppTime == 0.0 && m_bFrameMoving)
    {
        directx_buffer_cs.leave(true);
        neosmart::SetEvent(hEvent_directx);
        return 0;
    }
    if (m_bFrameMoving)
        while ((float)fElapsedAppTime < m_fMinFrameTime)
            fElapsedAppTime += DXUtil_Timer(TIMER_GETELAPSEDTIME);

    {
        Critical_section_lock lock(using_call_vectors_cs);
        rgl_debug_dx_copy.clear();
        rgl_debug_dx_copy.m_b.append(rgl_debug.m_b);
        rgl_debug_dx_copy.m_b.append(rglString(" "));
    }
    rgl_debug.clear();

    if (m_bFrameMoving || m_bSingleStep)
    {
        m_fTime = fAppTime;
        m_fElapsedTime = fElapsedAppTime;
        if (!rgl_keys.down[0x1d])
        {
            if (rgl_keys.down[2])
                rgl_debug_vector[0] += 0.005f;
            if (rgl_keys.down[3])
                rgl_debug_vector[1] += 0.005f;
            if (rgl_keys.down[4])
                rgl_debug_vector[2] += 0.005f;
            if (rgl_keys.down[5])
                rgl_debug_vector[3] += 0.005f;
            if (rgl_keys.down[6])
                rgl_debug_vector[0] -= 0.005f;
            if (rgl_keys.down[7])
                rgl_debug_vector[1] -= 0.005f;
            if (rgl_keys.down[8])
                rgl_debug_vector[2] -= 0.005f;
            if (rgl_keys.down[9])
                rgl_debug_vector[3] -= 0.005f;
        }
        rgl_renderer.clear_active_contexts();
        FrameMove();
        rgl_window_manager.display();
        m_bSingleStep = false;
    }
    directx_buffer_cs.leave(true);
    Render();
    UpdateStats();
    return 0;
}

void CD3DApplication::UpdateStats()
{
    static double s_last_time = 0.0; // 0x44df188
    static unsigned s_frames = 0;    // 0x44df190 frame count
    double fTime = DXUtil_Timer(TIMER_GETABSOLUTETIME);
    unsigned frames = s_frames + 1;
    s_frames = frames;
    if (fTime - s_last_time > 1.0)
    {
        s_frames = 0;
        float fps = (float)((double)frames / (fTime - s_last_time));
        s_last_time = fTime;
        m_38 = fps;
        snprintf(m_strFrameStats, 90, "%.02f fps", (double)fps);
        m_strFrameStats[89] = 0;
        if (basic_game.mode != 0)
        {
            int idx = rgl_window_manager.m_11354;
            rgl_window_manager.m_ping_samples[idx] =
                multiplayer_data.players[multiplayer_data.local_player_slot].ping;
            int next = idx + 1;
            rgl_window_manager.m_11354 = next > 24 ? 0 : next;
            rgl_window_manager.update_ping_samples_mesh();
        }
    }
}

int CD3DApplication::Run()
{
    SDL_Event ev;
    for (;;)
    {
        rgl_keys.mouse_wheel = 0;
        rgl_window_manager.m_mouse_wheel = 0;
        while (SDL_PollEvent(&ev))
        {
            switch (ev.type)
            {
            case 0x100: // SDL_QUIT
                m_bQuit = true;
                break;
            case 0x200: // SDL_WINDOWEVENT
                switch (ev.window.event)
                {
                case 7: // SDL_WINDOWEVENT_MINIMIZED
                    Pause(true);
                    m_bMinimized = true;
                    break;
                case 9: // SDL_WINDOWEVENT_RESTORED
                    Pause(false);
                    m_bMinimized = false;
                    break;
                }
                break;
            case 0x300: // SDL_KEYDOWN
                if (ev.key.scancode == 0x2a)
                {
                    last_key_pressed = 8;
                    break;
                }
                // fall through
            case 0x303: // SDL_TEXTINPUT
                if (ev.text.text[0] != 1)
                    last_key_pressed = ev.text.text[0];
                break;
            case 0x403: // SDL_MOUSEWHEEL
                if (ev.wheel.y > 0)
                {
                    rgl_keys.mouse_wheel = 120;
                    rgl_window_manager.m_mouse_wheel += 120;
                }
                else if (ev.wheel.y < 0)
                {
                    rgl_keys.mouse_wheel = -120;
                    rgl_window_manager.m_mouse_wheel -= 120;
                }
                break;
            }
        }
        if (m_bQuit)
        {
            FinalCleanup();
            return 0;
        }
        Render3DEnvironment();
    }
}

CD3DApplication::CD3DApplication()
{
    m_bQuit = false;
    m_fMinFrameTime = 0.0f;
    m_18 = 0;
    b_1c = true;
    m_fTime = 0.0;
    b_1d = false;
    _pad_10[0] = 0;
    m_fElapsedTime = 0.0;
    m_bMinimized = false;
    m_38 = 0.0f;
    _pad_1f[0] = 0;
    _pad_1f[1] = 0;
    b_21 = false;
    b_22 = false;
    m_bFrameMoving = true;
    m_bSingleStep = false;
    _pad_3c[0] = 0;
    m_strFrameStats[0] = 0;
    m_f0 = 400;
    m_f4 = 300;
    _pad_f9[0] = 0;
    DXUtil_Timer_Init();
    Pause(true);
    _pad_f8[0] = 1;
}

void CD3DApplication::Pause(bool bPause)
{
    static int dwAppPausedCount = 0;

    if (basic_game.mode != 0 && dwAppPausedCount == 0)
        return;

    dwAppPausedCount += (bPause ? 1 : -1);
    b_1d = (dwAppPausedCount == 0);

    if (bPause && dwAppPausedCount == 1)
    {
        if (!m_bFrameMoving)
            return;
        DXUtil_Timer(TIMER_STOP);
    }

    if (dwAppPausedCount == 0 && m_bFrameMoving)
        DXUtil_Timer(TIMER_START);
}

int CD3DApplication::Reset3DEnvironment()
{
    directx_cs.enter(true);
    rgl_rm.garbage_collect_render_target_textures(true);
    if (b_22)
    {
        b_22 = false;
        InvalidateDeviceObjects_Imp();
    }
    finish_directx_calls();
    timespec ts;
    ts.tv_sec = 0;
    ts.tv_nsec = 500000000;
    nanosleep(&ts, 0);
    if (game_screen.active_windows().size() != 0)
    {
        Game_window *window = game_screen.window(game_screen.active_windows().back());
        // Slot cast keeps the mouse_visible call a plain indirect call (the target loads the
        // vtable slot and calls through it rather than devirtualising it).
        typedef bool (*mouse_visible_fn)(Game_window *);
        rgl_window_manager.set_mouse_visible(
            ((mouse_visible_fn *)(*(void ***)window))[0x58 / sizeof(void *)](window));
    }
    int hr = RestoreDeviceObjects_Imp();
    finish_directx_calls();
    b_22 = true;
    if (!m_bFrameMoving)
    {
        m_bSingleStep = true;
        DXUtil_Timer(TIMER_START);
        DXUtil_Timer(TIMER_STOP);
    }
    set_rgl_need_to_reset_device(false);
    directx_cs.leave(true);
    return hr;
}

void CD3DApplication::Cleanup3DEnvironment()
{
    neosmart::WaitForEvent(hEvent_directxcopy_end, 0xFFFFFFFF);
    directx_cs.enter(true);
    if (b_22)
    {
        b_22 = false;
        InvalidateDeviceObjects_Imp();
    }
    finish_directx_calls();
    if (b_21)
    {
        b_21 = false;
        DeleteDeviceObjects();
    }
    finish_directx_calls();
    m_0c = 1;
    rgl_gc.m_e0 = 0;
    directx_cs.leave(true);
}
