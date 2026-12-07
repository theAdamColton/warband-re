#ifndef WBRE_STARTING_WINDOW_H
#define WBRE_STARTING_WINDOW_H

#include "basic_game.h"
#include "game_screen.h"
#include "game_window.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_entity.h"
#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_popup.h"
#include "../src/rgl/rgl_progressbar_widget.h"
#include "../src/rgl/rgl_renderer.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_widget.h"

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

// Minimal stand-in (as in process_ini_file.cpp): the real rgl_ini_file.h's inline
// get_hex_value_with_key() body would get inlined here, while the original calls
// it out of line. Same mangled name, so the call resolves to the real function.
class rglIni_file
{
  public:
    unsigned int get_hex_value_with_key(const rglString &key);
};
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

    bool do_load();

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

    // WBRE_EQUIV _ZN15Starting_window8activateEv: identical statements, calls, order, constants and
    // field offsets (clear_all, f_214/f_218 stores, root window + progressbar, the vertex-shader
    // gamma loop over face_corners with powf(x,2.2)/rgl_vec4_to_argb and the 0x1000000 flag OR,
    // application_load_game_variables(true), the hint text widget with its set_text_flags(0x10)/
    // set_text_size/set_text_color ini lookup, the game_logo image, the load_menu_back_a background
    // with its warning/new-rglMesh/default-material/add_rectangle fallback, set_mesh, the
    // rescale_mesh_2d((1.0,0.7505),(0,0)), and the m_170/m_208/m_40c/m_20c/m_210 stores); GCC 5.4
    // differs only in codegen: it lays the gamma loop out cold (0x3a8) with the mesh pointer in r14
    // and the count in a rotated bottom-tested loop, sinks the application_load_game_variables call
    // onto the loop path, and picks different registers/frame slots elsewhere.
    void activate()
    {
        rgl_window_manager.clear_all();
        f_214 = 10;
        f_218 = 0;
        {
            rglString name("starting");
            m_root = widget_create_root_window(name, true);
        }
        m_160 = create_progressbar(m_root, 0.1f, 0.07f, 0.8f, 0.03f);
        if (rgl_config.get_use_vertex_shaders())
        {
            rglMesh *mesh = ((rglProgressbar_widget *)m_160)->m_handle_mesh;
            if (mesh != 0 && (mesh->f_158 & 0x1000000) == 0 && mesh->has_own_faces)
            {
                int count = (int)mesh->face_corners.size();
                for (int i = 0; i < count; ++i)
                {
                    rglCorner &corner = mesh->face_corners[i];
                    unsigned int color = corner.u0;
                    rglVec3 v;
                    v.x = ((color >> 16) & 0xff) / 255.0f;
                    v.y = ((color >> 8) & 0xff) / 255.0f;
                    v.z = (color & 0xff) / 255.0f;
                    v.w = (float)(color >> 24) / 255.0f;
                    v.x = powf(v.x, 2.2f);
                    v.y = powf(v.y, 2.2f);
                    v.z = powf(v.z, 2.2f);
                    unsigned int argb = rgl_vec4_to_argb(v);
                    corner.u0 = argb;
                    corner.u2 = argb;
                }
                mesh->f_158 |= 0x1000000;
            }
        }
        application_load_game_variables(true);
        {
            rglString text("");
            m_158 = create_simple_text(m_root, text, 0.0f, 0.025f, 1.0f, 0.04f);
        }
        {
            // Slot casts keep these calls plain indirect virtual calls (the original
            // went through the vtable slots rather than the known overrides).
            unsigned int flags = 0x10;
            typedef void (*set_text_flags_fn)(rglWidget_base *, unsigned int const &);
            ((set_text_flags_fn *)(*(void ***)m_158))[0x110 / sizeof(void *)](m_158, flags);
            rglVec2 text_size{0.03f, 0.03f};
            typedef void (*set_text_size_fn)(rglWidget_base *, rglVec2 const &);
            ((set_text_size_fn *)(*(void ***)m_158))[0x100 / sizeof(void *)](m_158, text_size);
        }
        unsigned int text_color;
        {
            rglString key("starting_window_progress_text_color");
            text_color = game_variables_ini.get_hex_value_with_key(key);
        }
        if (text_color == 0)
            text_color = 0xffbbaa22;
        {
            typedef void (*set_text_color_fn)(rglWidget_base *, unsigned int const &);
            ((set_text_color_fn *)(*(void ***)m_158))[0x180 / sizeof(void *)](m_158, text_color);
        }
        {
            rglString mesh_name("game_logo");
            rglString image_name("warrider_logo");
            float a = -1.0f;
            float b = -1.0f;
            float c = 0.0f;
            float d = 0.0f;
            m_168 = widget_create_image(m_root, mesh_name, image_name, a, b, c, d);
        }
        rglMesh *background = rgl_rm.search_mesh(rglString("load_menu_back_a"));
        if (background != 0)
        {
            background = background->create_copy();
        }
        else
        {
            rgl_warning("Could not load \"load_menu_back_a\" mesh for loading window background, "
                        "please check you module loads all up-to-date cores");
            background = new rglMesh();
            background->material = rgl_rm.get_default_material();
            rglVec3 base{0.0f, 0.0f, 0.0f};
            rglVec2 size{1.0f, 1.0f};
            rglVec2 uv0{0.0f, 0.0f};
            rglVec2 uv1{1.0f, 1.0f};
            unsigned int color = 0xffbbbbbb;
            background->add_rectangle(base, size, uv0, uv1, color);
            unsigned int red = 0xffff0000;
            typedef void (*set_text_color_fn)(rglWidget_base *, unsigned int const &);
            ((set_text_color_fn *)(*(void ***)m_158))[0x180 / sizeof(void *)](m_158, red);
        }
        {
            typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
            ((set_mesh_fn *)(*(void ***)m_root))[0x120 / sizeof(void *)](m_root, RGL_WIDGET_MESH_0,
                                                                         background);
        }
        if (m_root->meshes[0] != 0)
        {
            rglVec2 a{1.0f, 0.7505f};
            rglVec2 b{0.0f, 0.0f};
            m_root->meshes[0]->rescale_mesh_2d(a, b);
        }
        m_170 = "";
        m_208 = 0;
        m_40c = SDL_GetTicks();
        m_20c = 0;
        m_210 = 1;
    }

    bool full_screen()
    {
        return true;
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