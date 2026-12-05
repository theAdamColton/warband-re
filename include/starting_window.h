#ifndef WBRE_STARTING_WINDOW_H
#define WBRE_STARTING_WINDOW_H

#include "basic_game.h"
#include "game_screen.h"
#include "game_window.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_progressbar_widget.h"
#include "../src/rgl/rgl_renderer.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_widget.h"

extern "C" unsigned int SDL_GetTicks();
extern int rgl_dont_supress_initial_warnings;
extern int rgl_HLSL_mode;
int initialize_dx_effect();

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

    bool full_screen()
    {
        return true;
    }

  private:
    char pad_150[8];       // 0x150
    rglWidget_base *m_158; // 0x158 loading hint text widget
    rglWidget_base *m_160; // 0x160 loading progress bar widget
    char pad_168[8];       // 0x168
    rglString m_170;       // 0x170
    int m_208;             // 0x208 loading step
    int m_20c;             // 0x20c loading sub-step
    int m_210;             // 0x210 loading sub-steps per step
    char pad_214[0x14];    // 0x214
    rglString m_228;       // 0x228
    rglString m_2c0;       // 0x2c0
    rglString m_358;       // 0x358
    char pad_400[0x1c];    // 0x400
    int m_40c;             // 0x40c
};

#endif