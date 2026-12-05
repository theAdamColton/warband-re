// CMyD3DApplication: the game's D3D application subclass.
#include "../../include/my_d3d_app.h"

#include "../rgl/rgl_keys.h"
#include "../rgl/rgl_renderer.h"
#include "../rgl/rgl_graphics_context.h"
#include "../rgl/rgl_resource_manager.h"
#include "../../include/rgl_window_manager.h"
#include "../rgl/rgl_opengl_effect.h"
#include "../rgl/rgl_io.h"
#include "../rgl/rgl_ini_file.h"
#include "../../include/language_manager.h"

#include <math.h>

bool directx_thread_step_inner(void *);
void process_all_directx_calls(bool &);
extern neosmart::neosmart_event_t_ *hEvent_directxcopy_end;
extern rglOpenGL_effect *g_pEffect;

// WBRE_WIP _ZN17CMyD3DApplicationD0Ev: destructor requires member layout
// WBRE_WIP _ZN17CMyD3DApplicationD1Ev: destructor requires member layout
// WBRE_WIP _ZN17CMyD3DApplicationD2Ev: destructor requires member layout

extern int rgl_HLSL_mode;
extern bool rgl_HDR_mode_selected;
extern bool rgl_DOF_mode_selected;
extern rglString mod_dir;
extern rglIni_file game_variables_ini;
void initialize_dx_effect_Imp();

CMyD3DApplication::CMyD3DApplication()
{
    m_f0 = 400;
    m_f4 = 300;
    m_100 = new CD3DFont();
    rgl_HLSL_mode = 1;
}

CMyD3DApplication application;

void CMyD3DApplication::launch_game() {}

// WBRE_EQUIV _ZN17CMyD3DApplication17InitDeviceObjectsEv: identical calls/control flow; GCC lays the twelve named rglString locals out in the opposite stack-slot direction (ours ascending, target descending), changing only frame offsets/destructor order
bool CMyD3DApplication::InitDeviceObjects()
{
    directx_cs.enter(true);
    rgl_gc.restore_device();
    *(unsigned char *)((char *)&rgl_gc + 0xf4) = 0;
    rgl_HDR_mode_selected = rgl_config.m_at_0x128 != 0;
    rgl_DOF_mode_selected = rgl_config.m_at_0x124 != 0;
    app.load_game_variables();
    if (rgl_HLSL_mode != 0)
        initialize_dx_effect_Imp();
    {
        rglString key0("new_buffer_size_dx7_regular_ffp_dynamic");
        game_variables_ini.get_int_value_with_key(key0);
        rglString key1("new_buffer_size_dx7_regular_ffp_static");
        game_variables_ini.get_int_value_with_key(key1);
        rglString key2("new_buffer_size_normal_map_skinning_dynamic");
        game_variables_ini.get_int_value_with_key(key2);
        rglString key3("new_buffer_size_normal_map_skinning_static");
        game_variables_ini.get_int_value_with_key(key3);
        rglString key4("new_buffer_size_normal_map_dynamic");
        game_variables_ini.get_int_value_with_key(key4);
        rglString key5("new_buffer_size_normal_map_static");
        game_variables_ini.get_int_value_with_key(key5);
        rglString key6("new_buffer_size_skinning_dynamic");
        game_variables_ini.get_int_value_with_key(key6);
        rglString key7("new_buffer_size_skinning_static");
        game_variables_ini.get_int_value_with_key(key7);
        rglString key8("new_buffer_size_regular_dynamic");
        game_variables_ini.get_int_value_with_key(key8);
        rglString key9("new_buffer_size_regular_static");
        game_variables_ini.get_int_value_with_key(key9);
        rglString key10("new_buffer_size_regular_ffp_dynamic");
        game_variables_ini.get_int_value_with_key(key10);
        rglString key11("new_buffer_size_regular_ffp_static");
        game_variables_ini.get_int_value_with_key(key11);

        rgl_renderer.m_0 = 0;
        rgl_renderer.m_4 = 1;
        rgl_renderer.m_8 = 2;
        rgl_renderer.m_c = 3;
        rgl_renderer.m_cac8 = 4;
        rgl_renderer.restore_hardcoded_fxs_Imp();
    }
    int index = -1;
    rgl_rm.init_resources(1, mod_dir, index);
    directx_cs.leave(true);
    return false;
}

// WBRE_EQUIV _ZN17CMyD3DApplication18update_screen_infoEv: same statements; GCC lays the two message
// blocks out cold (the early-return epilogue is the fallthrough) instead of the target's inline show path
// and shared tail, giving 491 vs 478 bytes
void CMyD3DApplication::update_screen_info()
{
    bool widescreen = rgl_window_manager.m_4ea0;
    if (widescreen && !(widescreen = rgl_window_manager.m_4ea1))
        widescreen = rgl_window_manager.m_feb8 <= 0.5f;

    rgl_window_manager.m_c38 = rgl_config.m_at_0xf4;
    rgl_window_manager.m_client_height = rgl_config.m_at_0xf8;

    float ratio = sqrtf((float)rgl_config.m_at_0xf8 / (float)rgl_config.m_at_0xf4);
    rgl_window_manager.m_c44 = ratio;
    rgl_window_manager.m_c40 = 1.0f / ratio;
    rgl_window_manager.m_feb8 =
        ((float)rgl_window_manager.m_client_height / (float)rgl_window_manager.m_c38) / 0.75f;

    const rglString *label;
    if (rgl_window_manager.m_4ea0 && (rgl_window_manager.m_4ea1 || rgl_window_manager.m_feb8 <= 0.5f))
    {
        if (widescreen)
            return;
        label = &language_manager.get_text(rglString("ui_widescreen_mode_on"));
    }
    else
    {
        if (!widescreen)
            return;
        label = &language_manager.get_text(rglString("ui_widescreen_mode_off"));
    }

    int color = -1;
    bool flag = false;
    rgl_window_manager.post_message_line(*label, color, flag);
    rgl_log << "\n" << *label << "\n";
}

bool CMyD3DApplication::InvalidateDeviceObjects()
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
        call.code = 0;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
    return false;
}

bool CMyD3DApplication::RestoreDeviceObjects()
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
        call.code = 1;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
    return false;
}

int CMyD3DApplication::FindBestFullscreenMode(bool, bool)
{
    return 1;
}

void CMyD3DApplication::update_graphic_settings()
{
    CD3DApplication::Cleanup3DEnvironment();
    CD3DApplication::Initialize3DEnvironment();
}

bool CMyD3DApplication::FinalCleanup()
{
    app.FinalCleanup();
    return false;
}

bool CMyD3DApplication::OneTimeSceneInit()
{
    app.OneTimeSceneInit();
    return false;
}

bool CMyD3DApplication::Render()
{
    neosmart::SetEvent(hEvent_directx);
    return false;
}

void refresh_video_memory()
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
        call.code = 0xc;
        call.param = 0;
        directx_calls.emplace_back(std::move(call));
    }
}

void refresh_video_memory_Imp()
{
    application.InvalidateDeviceObjects_Imp();
    application.RestoreDeviceObjects_Imp();
}

void directx_thread_step(void *param)
{
    if (!directx_thread_step_inner(param))
        neosmart::SetEvent(hEvent_directxcopy_end);
    bool done = false;
    process_all_directx_calls(done);
}

bool CMyD3DApplication::InvalidateDeviceObjects_Imp()
{
    if (rgl_renderer.m_90)
    {
        rgl_rm.return_render_target_texture(rgl_renderer.m_90);
        rgl_renderer.m_90 = nullptr;
    }
    rgl_renderer.m_14 = 0xffffffff;
    rgl_renderer.m_18 = 0xffffffff;
    rgl_renderer.m_20 = 0xffffffff;
    rgl_renderer.m_10 = 0;
    rgl_gc.invalidate_resources();
    rgl_rm.invalidate_resources();
    return false;
}

bool CMyD3DApplication::RestoreDeviceObjects_Imp()
{
    m_100->RestoreDeviceObjects();
    update_screen_info();
    rgl_gc.m_e0 = m_0c;
    rgl_gc.restore_device();
    rgl_renderer.restore_resources();
    rgl_rm.restore_resources(g_pEffect);
    rgl_window_manager.restore_mouse_visible();
    return false;
}

bool CMyD3DApplication::DeleteDeviceObjects()
{
    rgl_rm.delete_resources();
    if (rgl_renderer.m_cac0)
    {
        delete rgl_renderer.m_cac0;
        rgl_renderer.m_cac0 = nullptr;
    }
    if (rgl_renderer.m_cab8)
    {
        delete rgl_renderer.m_cab8;
        rgl_renderer.m_cab8 = nullptr;
    }
    rglRender_context *ctx = (rglRender_context *)rgl_renderer.m_contexts;
    rglRender_context *end = (rglRender_context *)(rgl_renderer.m_contexts + sizeof(rgl_renderer.m_contexts));
    do
    {
        ctx->cleanup();
        ctx = (rglRender_context *)((char *)ctx + sizeof(rglRender_context));
    } while (ctx != end);
    return false;
}

extern "C" void SteamAPI_RunCallbacks();
extern unsigned char quit_application;
void restore_animation_data();
int initialize_dx_effect();

// WBRE_EQUIV _ZN17CMyD3DApplication9FrameMoveEv: GCC 5.4 codegen only: this/temp held in rbx/rbp swapped and the two cold key[0x1d] check blocks laid out in the opposite order (same size/relocations otherwise)
bool CMyD3DApplication::FrameMove()
{
    app.m_fElapsedTime = m_fElapsedTime;
    app.FrameMove();

    if (rgl_config.edit_mode != 0)
    {
        if (rgl_keys.clicked(0x21) && (rgl_keys.down[0x9d] || rgl_keys.down[0x1d]))
        {
            if (rgl_HLSL_mode)
            {
                initialize_dx_effect();
                {
                    int color = -1;
                    rglString text("Effect file recompiled.");
                    bool flag = false;
                    rgl_window_manager.post_message_line(text, color, flag);
                }
                rgl_rm.restore_hlsl_techniques();
            }
            rgl_renderer.restore_hardcoded_fxs();
        }
    }
    if (rgl_config.edit_mode != 0)
    {
        if (rgl_keys.clicked(0x32) && (rgl_keys.down[0x9d] || rgl_keys.down[0x1d]))
        {
            if (rgl_keys.down[0x36] || rgl_keys.down[0x2a])
            {
                restore_animation_data();
                int color = -1;
                rglString text("Animation data restored.");
                bool flag = false;
                rgl_window_manager.post_message_line(text, color, flag);
            }
        }
    }
    SteamAPI_RunCallbacks();
    if (quit_application)
        m_bQuit = true;
    return false;
}
