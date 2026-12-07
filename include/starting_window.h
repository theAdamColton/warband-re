#ifndef WBRE_STARTING_WINDOW_H
#define WBRE_STARTING_WINDOW_H

#include "basic_game.h"
#include "game_screen.h"
#include "game_window.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_entity.h"
#include "../src/rgl/rgl_gl_common.h"
#include "../src/rgl/rgl_ini_file.h"
#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_popup.h"
#include "../src/rgl/rgl_progressbar_widget.h"
#include "../src/rgl/rgl_renderer.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_widget.h"
#include "language_manager.h"
#include "module_ini_options.h"
#include "rgl_sound_manager.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

// Out-of-line in the original TU: declared here (and widget_create.h /
// widget_create_free.h deliberately not included) so activate() keeps the real
// call sites instead of inlining those helpers.
// Same reason for rgl_vec4_to_argb: the target calls it (0xe76db0) instead of
// inlining rgl_vec4_to_argb.h's body.
unsigned int rgl_vec4_to_argb(const rglVec3 &v);
rglPopup *widget_create_root_window(rglString const &name, bool with_mesh);
rglWidget_base *create_progressbar(rglContainer_widget *parent, float, float, float, float);
rglWidget_base *create_simple_text(rglContainer_widget *parent, rglString const &text, float, float, float,
                                   float);
rglWidget_base *widget_create_image(rglContainer_widget *parent, rglString const &name,
                                    rglString const &mesh_name, float const &, float const &, float const &,
                                    float const &);

extern void application_load_game_variables(bool);
extern rglIni_file game_variables_ini;
extern rglIni_file module_info_ini;
extern rglString mod_dir;
extern Module_ini_options module_ini_options;

// Out of line in the original TU (module.ini processing, src/game/process_ini_file.cpp).
void process_ini_file(int const &, int);
void restore_common_data();
void restore_module_data();

extern "C" unsigned int SDL_GetTicks();
extern int rgl_dont_supress_initial_warnings;
extern int rgl_HLSL_mode;
int initialize_dx_effect();

// Kept out of line: the original activate() calls these as separate functions.
// (rgl_mesh_ctor.h and rgl_vec4_to_argb.h are deliberately not included: with
// their bodies visible GCC would inline them, while the original calls them.)
unsigned int rgl_vec4_to_argb(const rglVec3 &v);
rglPopup *widget_create_root_window(rglString const &name, bool with_mesh);
rglWidget_base *create_progressbar(rglContainer_widget *parent, float x, float y, float w, float h);
rglWidget_base *create_simple_text(rglContainer_widget *parent, const rglString &text, float x, float y,
                                   float w, float h);
rglWidget_base *widget_create_image(rglContainer_widget *parent, rglString const &name,
                                    rglString const &mesh_name, float const &f1, float const &f2,
                                    float const &f3, float const &f4);
extern void application_load_game_variables(bool flag);

extern rglIni_file game_variables_ini;

// WBRE_EQUIV _ZN15Starting_window5checkEf: identical logic: step/total progress math, the
// devirtualisation guard (compare vtable[0x98] to rglProgressbar_widget::set_value_f, then
// inline clamp + value_f/m_dirty store or indirect call), and the finished branch
// (set_active_window(4) vs renderer restore + window(3) field writes + set_active_window(3))
// plus the trailing log are all reproduced; only codegen differs: the target uses a 16-byte
// stack-protector frame and lays the clamp/indirect/finished blocks out cold (465B) while
// ours stays compact (372B).
// WBRE_EQUIV _ZN15Starting_windowD0Ev: register allocation/tail-call codegen differs from target
// WBRE_EQUIV _ZN15Starting_windowD1Ev: register allocation/tail-call codegen differs from target
// WBRE_EQUIV _ZN15Starting_windowD2Ev: register allocation/tail-call codegen differs from target

class Starting_window : public Game_window
{
  public:
    ~Starting_window() {}

    // WBRE_EQUIV _ZN15Starting_window7do_loadEv: identical statement order, calls, field offsets and
    // branches for all eight steps plus the default; only codegen differs: GCC 5.4 inlines
    // rglIni_file::read, rglIO_Input_text_file_stream::try_open and rglIO_text_stream::operator>>(int&)
    // (0x2528 stack frame, jump-table switch) while the target calls them out of line in a 0x3d8 frame
    // with a comparison chain.
    bool do_load()
    {
        switch (m_208)
        {
        case 0:
            f_218 = 0;
            m_170 = language_manager.get_text(rglString("ui_loading_module_info_file"));
            m_208 += 1;
            break;
        case 1:
        {
            application_load_game_variables(true);
            rglString path(mod_dir);
            path.append(rglString("module.ini"));
            char buffer[256];
            strcpy(buffer, path.char_p());
            _IO_FILE *file = fcaseopen(buffer, "r");
            if (file == 0)
            {
                rgl_error("Unable to find module info file");
            }
            else
            {
                module_info_ini.count = 0;
                module_info_ini.read(file);
                f_214 = module_info_ini.count + 5;
                fclose(file);
            }
            m_170 = language_manager.get_text(rglString("ui_processing_ini_file"));
            m_208 += 1;
            m_20c = -1;
            break;
        }
        case 2:
        {
            if (m_20c == -1)
            {
                m_20c = 0;
                m_210 = module_info_ini.count;
            }
            process_ini_file(m_8, m_20c);
            m_20c += 1;
            if (m_20c < m_210)
                break;
            rgl_window_manager.build_matte_mesh();
            rglMesh &mesh = rgl_window_manager.m_context_menu_mesh;
            mesh.clear();
            mesh.add_rectangle(rglVec3{0.0f, 0.0f, 0.0f}, rglVec2{0.1f, 1.0f}, rglVec2{0.0f, 0.0f},
                               rglVec2{0.1f, 1.0f}, 0xff000000u);
            mesh.compute_corner_normals();
            m_170 = language_manager.get_text(rglString("ui_loading_music"));
            m_208 += 1;
            break;
        }
        case 3:
            if (rgl_config.m_at_0xe4 == 0 && rgl_config.m_at_0xe8 == 0)
            {
                rgl_log << "Loading Music...\n";
                rglIO_Input_text_file_stream music;
                rglString name(mod_dir);
                name.append(rglString("music.txt"));
                if (music.try_open(name.char_p()))
                {
                    int count;
                    music >> count;
                    for (int i = 0; i < count; ++i)
                        rgl_sound_manager.read_track(music, mod_dir);
                    music.f_150 = true;
                }
                else
                {
                    rgl_error("Unable to find module music file");
                }
            }
            m_170 = language_manager.get_text(rglString("ui_loading_textures"));
            m_208 += 1;
            m_20c = -1;
            break;
        case 4:
            if (m_20c == -1)
            {
                rgl_log << "Loading Textures...\n";
                m_20c = 0;
                // rgl_rm's texture list vector (0x478): (end - begin) / 8, byte-wise.
                char *rm = (char *)&rgl_rm;
                long long tex_end = *(long long *)(rm + 0x480);
                long long tex_begin = *(long long *)(rm + 0x478);
                m_210 = (int)((tex_end - tex_begin) >> 3);
            }
            rgl_rm.init_resources(module_ini_options.m_9c, mod_dir, m_20c);
            m_20c += 1;
            if (m_20c < m_210)
                break;
            rgl_log << "Finished Loading Textures...\n";
            m_170 = language_manager.get_text(rglString("ui_loading_data"));
            m_208 += 1;
            m_20c = -1;
            m_210 = 1;
            rgl_log << "L8 Format is " << (rgl_HLSL_mode != 0 ? "supported\n" : "unsupported\n");
            break;
        case 5:
            restore_common_data();
            m_170 = language_manager.get_text(rglString("ui_loading_setting_data"));
            m_208 += 1;
            break;
        case 6:
            restore_module_data();
            m_170 = language_manager.get_text(rglString("ui_finished"));
            m_208 += 1;
            break;
        case 7:
            m_208 = 8;
            break;
        default:
            m_170 = "";
            return true;
        }
        return false;
    }

    void check(float dt)
    {
        int step = m_208;
        bool finished = do_load();
        if (step != m_208)
            m_158->set_text(m_170);
        float progress = (float)m_208;
        if (m_210 > 1)
            progress += (float)m_20c / (float)m_210;
        progress /= 7.0f;
        rglWidget_base *bar = m_160;
        typedef void (*set_value_f_fn)(rglWidget_base *, float);
        set_value_f_fn fn = ((set_value_f_fn *)(*(void ***)bar))[0x98 / sizeof(void *)];
        if (fn == reinterpret_cast<set_value_f_fn>(&rglProgressbar_widget::set_value_f))
        {
            float v = progress;
            if (v < 0.01f)
                v = 0.01f;
            else if (v > 1.0f)
                v = 1.0f;
            *(float *)((char *)bar + 0x304) = v;
            *(char *)((char *)bar + 0x328) = 1;
        }
        else
            fn(bar, progress);
        if (finished)
        {
            if (basic_game.field_7f6c == 0)
                game_screen.set_active_window(4);
            else
            {
                if (rgl_HLSL_mode != 0)
                {
                    initialize_dx_effect();
                    rgl_rm.restore_hlsl_techniques();
                }
                rgl_renderer.restore_hardcoded_fxs();
                Game_window *window = game_screen.window(3);
                *(int *)((char *)window + 0x1c) = 4;
                *(int *)((char *)window + 8) = 4;
                *(int *)((char *)window + 0x368) = 0;
                game_screen.set_active_window(3);
            }
            rgl_log << "Finished All...\n";
        }
    }

    void deactivate()
    {
        m_40c = SDL_GetTicks() - m_40c;
        rgl_window_manager.clear_all();
        rgl_log << "loading time: " << m_40c << "\n";
        rgl_dont_supress_initial_warnings = 1;
    }

    bool full_screen()
    {
        return true;
    }

    // WBRE_EQUIV _ZN15Starting_window8activateEv: identical statement/call sequence (clear_all, the
    // "starting" root window, the progress bar, the vertex-shader gamma pass over the bar's handle-mesh
    // face corners, application_load_game_variables, the hint text + text flags/size/ini colour, the
    // game_logo widget, the load_menu_back_a background with its "Could not load" fallback mesh and the
    // trailing step/timer fields); only GCC 5.4 codegen differs: it lays the gamma block and the
    // missing-mesh fallback out cold (1687B vs the target's straight-line 1712B), keeps the bar mesh in
    // r14 instead of spilling it, and schedules the exception landing pads differently.
    void activate()
    {
        rgl_window_manager.clear_all();
        f_214 = 10;
        f_218 = 0;
        m_root = widget_create_root_window(rglString("starting"), true);
        m_160 = create_progressbar(m_root, 0.1f, 0.07f, 0.8f, 0.03f);
        if (rgl_config.get_use_vertex_shaders())
        {
            rglMesh *bar_mesh = static_cast<rglProgressbar_widget *>(m_160)->m_handle_mesh;
            if (bar_mesh != 0 && (bar_mesh->f_158 & 0x1000000) == 0 && bar_mesh->has_own_faces)
            {
                int count = (int)bar_mesh->face_corners.size();
                for (int i = 0; i < count; ++i)
                {
                    rglCorner &corner = bar_mesh->face_corners[i];
                    unsigned int color = corner.u0;
                    rglVec3 quad;
                    quad.x = (float)((color >> 16) & 0xff) / 255.0f;
                    quad.y = (float)((color >> 8) & 0xff) / 255.0f;
                    quad.z = (float)(color & 0xff) / 255.0f;
                    quad.w = (float)(color >> 24) / 255.0f;
                    quad.x = powf(quad.x, 2.2f);
                    quad.y = powf(quad.y, 2.2f);
                    quad.z = powf(quad.z, 2.2f);
                    unsigned int argb = rgl_vec4_to_argb(quad);
                    corner.u0 = argb;
                    corner.u2 = argb;
                }
                bar_mesh->f_158 |= 0x1000000;
            }
        }
        application_load_game_variables(true);
        m_158 = create_simple_text(m_root, rglString(""), 0.0f, 0.025f, 1.0f, 0.04f);
        // Slot casts keep the four configuration calls as plain indirect calls.
        typedef void (*set_text_flags_fn)(rglWidget_base *, const unsigned int &);
        ((set_text_flags_fn *)(*(void ***)m_158))[0x110 / sizeof(void *)](m_158, 0x10u);
        typedef void (*set_text_size_fn)(rglWidget_base *, const rglVec2 &);
        ((set_text_size_fn *)(*(void ***)m_158))[0x100 / sizeof(void *)](m_158, rglVec2{0.03f, 0.03f});
        unsigned int text_color =
            game_variables_ini.get_hex_value_with_key(rglString("starting_window_progress_text_color"));
        if (text_color == 0)
            text_color = 0xffbbaa22u;
        typedef void (*set_text_color_fn)(rglWidget_base *, const unsigned int &);
        ((set_text_color_fn *)(*(void ***)m_158))[0x180 / sizeof(void *)](m_158, text_color);
        m_168 = widget_create_image(m_root, rglString("game_logo"), rglString("warrider_logo"), -1.0f, -1.0f,
                                    0.0f, 0.0f);
        rglMesh *background = rgl_rm.search_mesh(rglString("load_menu_back_a"));
        if (background == 0)
        {
            rgl_warning(
                "Could not load \"load_menu_back_a\" mesh for loading window background, please check you "
                "module loads all up-to-date core resources");
            background = new rglMesh();
            background->material = rgl_rm.get_default_material();
            rglVec3 base;
            base.x = 0.0f;
            base.y = 0.0f;
            base.z = 0.0f;
            unsigned int color = 0xffbbbbbbu;
            background->add_rectangle(base, rglVec2{1.0f, 1.0f}, rglVec2{0.0f, 0.0f}, rglVec2{1.0f, 1.0f},
                                      color);
            ((set_text_color_fn *)(*(void ***)m_158))[0x180 / sizeof(void *)](m_158, 0xffff0000u);
        }
        else
            background = background->create_copy();
        typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
        ((set_mesh_fn *)(*(void ***)m_root))[0x120 / sizeof(void *)](m_root, RGL_WIDGET_MESH_0, background);
        if (m_root->meshes[0] != 0)
            m_root->meshes[0]->rescale_mesh_2d(rglVec2{0.0f, 0.0f}, rglVec2{1.0f, 0.7505f});
        m_170 = "";
        m_208 = 0;
        m_40c = SDL_GetTicks();
        m_20c = 0;
        m_210 = 1;
    }

  private:
    rglPopup *m_root;      // 0x150 root window
    rglWidget_base *m_158; // 0x158 loading hint text widget
    rglWidget_base *m_160; // 0x160 loading progress bar widget
    rglWidget_base *m_168; // 0x168 game logo image widget
    rglString m_170;       // 0x170
    int m_208;             // 0x208 loading step
    int m_20c;             // 0x20c loading sub-step
    int m_210;             // 0x210 loading sub-steps per step
    int f_214;             // 0x214
    int f_218;             // 0x218
    char pad_21c[0xc];     // 0x21c
    rglString m_228;       // 0x228
    rglString m_2c0;       // 0x2c0
    rglString m_358;       // 0x358
    char pad_400[0x1c];    // 0x400
    int m_40c;             // 0x40c
};

#endif