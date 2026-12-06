// Reconstructed Options_window: a game window that takes the full screen
// and sets a flag on deactivate before clearing all windows.

#ifndef WBRE_OPTIONS_WINDOW_H
#define WBRE_OPTIONS_WINDOW_H

#include "game.h"
#include "game_window.h"
#include "language_manager.h"
#include "module_ini_options.h"
#include "rgl_window_manager.h"

#include <math.h>

#include "../src/rgl/rgl_gl_common.h"
#include "../src/rgl/rgl_snprintf.h"
#include "../src/rgl/rgl_widget.h"

extern Module_ini_options module_ini_options;

class Options_window : public Game_window
{
  public:
    virtual ~Options_window() {}

    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        m_298 = true;
        rgl_window_manager.clear_all();
    }

    // WBRE_EQUIV _ZN14Options_window18update_battle_sizeEv: identical float chain (same cvtsi2ss/mulss/floorf/cvttss2si conversions, same snprintf and virtual set_text calls) and the same rounding test -- the target folds the fraction comparison into an add-with-carry (ucomiss 0.5, frac; adc) while GCC 5.4 materialises it with setb; both add 1 when 0.5 < frac (and on NaN, since ucomiss sets CF). Only codegen differs (register allocation and the adc vs setb+add lowering).
    void update_battle_size()
    {
        char buf[0x40];
        float val = (float)(module_ini_options.m_250 - module_ini_options.m_24c) * rgl_config.m_at_0x84;
        float floored = floorf(val);
        float frac = val - floored;
        int result = module_ini_options.m_24c + (int)floored + !(frac <= 0.5f);
        rgl_snprintf(buf, 0x40, "%d", result);
        m_168->set_text(rglString(buf));
    }

    // Refreshes the window's difficulty-rating caption from the option sliders.
    // WBRE_EQUIV _ZN14Options_window24update_difficulty_ratingEv: identical float chain (same operands, order and association), same snprintf/virtual set_text calls and the same hide() call on the no-game path; only codegen differs (register allocation and scheduling, the m_at_0x7c test has the opposite polarity, and in a header TU GCC 5.4 speculatively devirtualizes hide() against its inline body instead of emitting a plain indirect call)
    void update_difficulty_rating()
    {
        if (cur_game == 0)
        {
            m_288->hide();
            return;
        }
        float scale = cur_game->field_778 != 0 ? 0.75f : 1.0f;
        float value = (rgl_config.m_at_0x84 - 0.5f) * 0.15f + 1.0f;
        value = value * scale;
        value = value * (1.0f - (float)rgl_config.m_at_0x48 * 0.09f);
        value = value * (1.0f - (float)rgl_config.m_at_0x4c * 0.15f);
        float wpn = (float)(rgl_config.m_at_0x54 - 2) * 0.15f + 1.0f;
        float pow_ = (float)(rgl_config.m_at_0x58 - 2) * 0.2f + 1.0f;
        value = value * (pow_ * wpn);
        if (rgl_config.m_at_0x7c == 1)
            value = value * 1.2f;
        value = value * ((float)rgl_config.lance_difficulty * 0.05f + 0.95f);
        value = value * ((float)rgl_config.m_at_0x50 * 0.05f + 0.9f);
        value = value * 100.01f;
        int rating = (int)value;
        char buf[0x80];
        {
            rglString key("ui_difficulty_rating_percentage");
            const rglString &text = language_manager.get_text(key);
            rgl_snprintf(buf, 0x80, text.char_p(), rating);
        }
        m_288->set_text(rglString(buf));
    }

  private:
    char pad_150[0x168 - 0x150]; // 0x150
    rglWidget_base *m_168;       // 0x168
    char pad_170[0x288 - 0x170]; // 0x170
    rglWidget_base *m_288;       // 0x288 difficulty-rating caption
    char pad_290[0x298 - 0x290]; // 0x290
    bool m_298;                  // 0x298
};

#endif
