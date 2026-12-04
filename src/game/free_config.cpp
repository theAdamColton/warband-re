// Free function: rgl_config.txt load at startup.

#include <stdio.h>

#include "../../include/basic_game.h"
#include "../rgl/rgl_gl_common.h"

// Local definition matching the global module_ini_options; only the flag at
// 0x1d8 is needed by this TU.
struct Module_ini_options_rgl
{
    char pad_[0x1d8];
    int m_at_0x1d8; // 0x1d8 non-zero: clamp m_at_0x128 to [0, 1]
};
extern Module_ini_options_rgl module_ini_options;

// WBRE_EQUIV _Z16read_config_filev: codegen-only diff: GCC schedules the saved-
// FILE* mov before the first null-check branch instead of after it (5 bytes at
// +0x18); semantics identical.
void read_config_file()
{
    FILE *f = basic_game.open_personal_common_file("rgl_config.txt", "r");
    if (!f)
        f = basic_game._open_local_application_file("rgl_config.txt", "r");
    if (f)
    {
        rgl_config.read(f);
        fclose(f);
    }
    else
    {
        rgl_config.m_at_0xf4 = 0;
        rgl_config.m_at_0xf8 = 0;
        f = basic_game.open_personal_common_file("rgl_config.txt", "w");
        rgl_config.write(f);
        fclose(f);
    }
    if (module_ini_options.m_at_0x1d8)
    {
        int v = rgl_config.m_at_0x128;
        int x = v > 1 ? 1 : v;
        if (x < 0)
            x = 0;
        rgl_config.m_at_0x128 = x;
    }
}