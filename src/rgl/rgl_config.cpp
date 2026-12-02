// rglConfig member functions.

#include "rgl_gl_common.h"

#include "../../include/basic_game.h"

// Local definition matching the global module_ini_options; only the flag at
// 0x27c is needed by this TU.
struct Module_ini_options
{
    char pad_[0x27c];
    int m_at_0x27c; // 0x27c on-demand textures ini flag
};
extern Module_ini_options module_ini_options;

bool rglConfig::use_ondemand_textures() const
{
    if (m_0xac)
        return true;
    return module_ini_options.m_at_0x27c != 0;
}

void save_rgl_config()
{
    rgl_log << "\nSaving options... ";
    FILE *f = basic_game.open_personal_common_file("rgl_config.txt", "w");
    if (f != nullptr)
    {
        rgl_config.write(f);
        fclose(f);
    }
    rgl_log << "OK!\n";
}
