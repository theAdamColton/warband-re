// process_ini_file: entry point of module.ini processing, shared with
// Starting_window::do_load().

#include "../../include/module_ini_options.h"

#include "../rgl/rgl_ini_file.h"

// Declared with C++ linkage here: the binary imports it mangled as
// _Z9fcaseopenPKcS0_ (see free_util.cpp for the definition). rgl_resource_manager.h
// and rgl_gl_common.h cannot be included because they declare it extern "C".
_IO_FILE *fcaseopen(const char *name, const char *mode);

void process_ini_file_step(int const &ini_file, int const &index, bool compat);

// Minimal class hierarchy for the log stream (defined in rgl_io.h, which
// cannot be included here because it declares fcaseopen with C linkage).
class rglIO_Stream
{
  public:
    virtual ~rglIO_Stream() {}
};
class rglIO_text_stream : public rglIO_Stream
{
  public:
    rglIO_text_stream &operator<<(const char *text);
};
class rglIO_Output_text_file_stream : public rglIO_text_stream
{
};
extern rglIO_Output_text_file_stream rgl_log;

// Minimal stand-in for rglResource_manager (only the two non-virtual methods
// used here are needed; the real class lives in rgl_resource_manager.h).
struct rglResource_manager
{
    void remove_gamma_from_mesh_vertex_colors();
    void update_meshes_ordered();
};
extern rglResource_manager rgl_rm;

extern Module_ini_options module_ini_options;
extern rglIni_file module_info_ini;

int option_dislay_wp[7];
float map_valid_min[2];
float map_valid_max[2];
int module_version_no;
int compatible_savegame_module_version_no;
int compatible_module_version_no;
rglIni_file compatibility_ini;

// WBRE_EQUIV _Z16process_ini_fileRKii: GCC 5.4 scheduling/codegen only: target hoists module_info_ini.count into ebx at entry and decrements it before the sign test, inlines the option_dislay_wp fill and reloads count after reset_to_default, while ours keeps count in ebp, tests before decrementing and emits the fill inline; control flow and semantics identical (553B vs 522B)
void process_ini_file(int const &module_ini, int param_2)
{
    int index = param_2;
    int count = module_info_ini.count;
    if (param_2 <= 0)
    {
        module_ini_options.reset_to_default();
        map_valid_max[0] = 50.0f;
        map_valid_max[1] = 50.0f;
        map_valid_min[0] = -50.0f;
        map_valid_min[1] = -50.0f;
        module_version_no = 0;
        compatible_module_version_no = 0;
        compatible_savegame_module_version_no = 0;
        int *p = option_dislay_wp;
        do
        {
            *p = 1;
            p++;
        } while (p != option_dislay_wp + 7);
        rgl_log << "\n Processing Ini File {\n";
        if (param_2 < 0)
        {
            int i = 0;
            while (i < count)
            {
                process_ini_file_step(module_ini, i, false);
                i++;
            }
            goto done;
        }
    }
    process_ini_file_step(module_ini, index, false);
done:
    if (index < 0 || index == count - 1)
    {
        if (module_ini_options.m_98 == 0)
        {
            rgl_log << "Module is not compatible with Warband, module will load all new compatibility "
                       "resources.\n";
            _IO_FILE *file = fcaseopen("warband_compatibility.ini", "r");
            if (file == 0)
            {
                rgl_log << "Could not load compatibility resources!\n";
            }
            else
            {
                rgl_log << "Loading compatibility resources: \n";
                compatibility_ini.read(file);
                int count = compatibility_ini.count;
                int i = 0;
                while (i < count)
                {
                    process_ini_file_step(module_ini, i, true);
                    i++;
                }
            }
        }
        rgl_rm.remove_gamma_from_mesh_vertex_colors();
        rgl_rm.update_meshes_ordered();
        rgl_log << "\n} //Processing Ini File Finished\n";
    }
}