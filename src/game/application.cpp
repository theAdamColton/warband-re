// Application methods.

#include "../../include/application.h"

#include "../rgl/rgl_string.h"

#include "../../include/language_manager.h"

#include <cstdio>

// Only the interface of rglIni_file is needed here so the constructor, read
// and destructor stay out of line as in the original translation unit.
class rglIni_file
{
  public:
    rglIni_file();
    ~rglIni_file() {}
    void read(_IO_FILE *file);

    struct Entry
    {
        rglString key;
        rglString value;
    } entries[0x1000];
    int count;
};

extern rglIni_file game_variables_ini;
extern rglString selected_module_name;
extern rglString mod_dir;
extern int rgl_give_performance_warnings;

void append_module_dir_path(rglString &dir);
void rgl_warning(const char *fmt, ...);
_IO_FILE *fcaseopen(const char *name, const char *mode);

void Application::load_language_csv_files()
{
    for (int i = 0; i < Language_Manager::NUM_BUCKETS; ++i)
    {
        language_manager.texts[i].clear();
        language_manager.ids[i].clear();
        language_manager.f29d90[i].clear();
    }
    language_manager.m_3ed88 = false;
    language_manager.load_csv_file(rglString(""));
    language_manager.load_csv_file(mod_dir);
}

// WBRE_EQUIV _ZN11Application19load_game_variablesEv: identical calls, branches and merge order; GCC places the two scoped rglString slots 0x10 lower (frame 0x148 vs 0x158), shifting every stack displacement.
void Application::load_game_variables()
{
    {
        rglString path("");
        append_module_dir_path(path);
        path.append(rglString("game_variables.txt"));
        FILE *file = fcaseopen(path.char_p(), "r");
        if (file)
        {
            game_variables_ini.read(file);
            fclose(file);
        }
    }
    if (selected_module_name != "Native")
    {
        rglString path("");
        path.append(rglString("Modules/Native/game_variables.txt"));
        FILE *file = fcaseopen(path.char_p(), "r");
        if (file)
        {
            rglIni_file *ini = new rglIni_file();
            ini->read(file);
            for (int i = 0; i < ini->count; i++)
            {
                for (int j = 0; j < game_variables_ini.count; j++)
                {
                    if (game_variables_ini.entries[j].key.same_as(ini->entries[i].key))
                        goto next_entry;
                }
                game_variables_ini.entries[game_variables_ini.count].key = ini->entries[i].key;
                game_variables_ini.entries[game_variables_ini.count].value = ini->entries[i].value;
                game_variables_ini.count++;
            next_entry:;
            }
            fclose(file);
            delete ini;
        }
        else if (rgl_give_performance_warnings)
        {
            rgl_warning("Default game_variables.txt cannot be loaded, make sure you have Native module "
                        "installed or set all game variables!");
        }
    }
}
