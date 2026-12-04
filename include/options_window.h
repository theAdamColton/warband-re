// Reconstructed Options_window: a game window that takes the full screen
// and sets a flag on deactivate before clearing all windows.

#ifndef WBRE_OPTIONS_WINDOW_H
#define WBRE_OPTIONS_WINDOW_H

#include "game_window.h"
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

    // WBRE_EQUIV _ZN14Options_window18update_battle_sizeEv: register allocation (rbp vs rbx for this), instruction selection (seta+add vs adc for float rounding comparison), ucomiss operand order differ; semantics identical
    void update_battle_size()
    {
        char buf[0x40];
        float val = (float)(module_ini_options.m_250 - module_ini_options.m_24c) * rgl_config.m_at_0x84;
        float floored = floorf(val);
        int result = module_ini_options.m_24c + (int)floored + (val - floored > 0.5f);
        rgl_snprintf(buf, 0x40, "%d", result);
        m_168->set_text(rglString(buf));
    }

  private:
    char pad_150[0x168 - 0x150]; // 0x150
    rglWidget_base *m_168;       // 0x168
    char pad_170[0x298 - 0x170]; // 0x170
    bool m_298;                  // 0x298
};

#endif
