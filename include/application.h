#ifndef WBRE_APPLICATION_H
#define WBRE_APPLICATION_H

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>

#include <new>

#include "../src/rgl/rgl_string.h"

// Steamworks / SDL entry points behind their C names (the pinned toolchain
// headers are not part of the tree).
extern "C" bool SteamAPI_Init();
extern "C" char *SDL_GetBasePath();

// Globals the boot sequence initialises (module list, module selection and the
// personal file that remembers the last module).
extern rglString module_dirs[];            // 0x40fde40
extern int num_modules;                    // 0x40ff140
extern int last_key_pressed;               // 0x44de300
extern rglString last_module_name;         // 0x20fd640
extern rglString selected_module_name;     // 0x20fd6e0
extern rglString mod_dir;                  // 0x20fd780
extern bool is_selected_module_from_steam; // 0x20fd598
extern unsigned char quit_application;     // 0x2101670
class Basic_game;
class Game;
class Mission;

extern Game *cur_game;        // 0x40fde28
extern Mission *cur_mission;  // 0x40f5b40
extern Basic_game basic_game; // 0x40f5b60 (only its address is passed)

// The (weak, inline) Mission constructor and the personal-file opener, reached
// through their mangled names: Application is where the mission singleton is
// created, but neither class definition is needed here (and pulling them in
// would re-sort the whole translation unit's inlining).
extern "C" void _ZN7MissionC1Ev(Mission *); // 0xf41710
extern "C" FILE *_ZN10Basic_game25open_personal_common_fileEPcS0_(Basic_game *, char *,
                                                                  char *); // 0x10d9d40

// A complete 0x59d68-byte type (sizeof(Mission)) whose constructor runs the
// mangled Mission constructor, so that creating the singleton is a plain
// new-expression and keeps its delete-on-throw cleanup path.
struct Mission_allocation
{
    char bytes[0x59d68];
    Mission_allocation()
    {
        _ZN7MissionC1Ev((Mission *)bytes);
    }
};

// Defined in src/game/free_module_list.cpp / src/game/free_module_dir.cpp /
// src/game/free_workshop_item.cpp.
void build_module_list(rglString *param_1, int &param_2);
bool is_item_from_workshop(rglString name);
rglString get_title_of_workshop_item(rglString title);
rglString get_path_of_workshop_item(rglString name);

class Application
{
  public:
    double m_fElapsedTime; // 0x00

    // Boots Steam (exiting when it is unavailable), moves into the game's base
    // directory, restores the module selected in the previous session and
    // creates the singleton mission.
    Application()
    {
        if (!SteamAPI_Init())
            exit(0);

        // MAX_PATH (260) bytes of base-path scratch.
        char path[0x104];
        strcpy(path, SDL_GetBasePath());
        chdir(path);

        last_key_pressed = -1;
        build_module_list(module_dirs, num_modules);
        selected_module_name = "Native";

        char buffer[0x80] = {0};
        FILE *file =
            _ZN10Basic_game25open_personal_common_fileEPcS0_(&basic_game, "last_module_warband", "r");
        if (file)
        {
            fgets(buffer, 0x80, file);
            char *newline = strchr(buffer, '\n');
            if (newline)
                *newline = 0;
            last_module_name.append(rglString(buffer));
            fclose(file);
            if (last_module_name.get_length() > 0)
            {
                if (is_item_from_workshop(last_module_name))
                {
                    selected_module_name = get_title_of_workshop_item(last_module_name);
                    is_selected_module_from_steam = true;
                }
                else
                {
                    is_selected_module_from_steam = false;
                    selected_module_name = last_module_name;
                }
            }
        }

        if (is_selected_module_from_steam)
        {
            mod_dir = get_path_of_workshop_item(selected_module_name);
            mod_dir.append(rglString("/"));
        }
        else
        {
            mod_dir = "";
            mod_dir.append(rglString("Modules/"));
            mod_dir.append(selected_module_name);
            mod_dir.append(rglString("/"));
        }

        quit_application = 0;
        cur_game = 0;
        cur_mission = (Mission *)new Mission_allocation();
    }

    ~Application() {}
    void FrameMove();
    void FinalCleanup();
    void OneTimeSceneInit();
    void load_language_csv_files();
    void load_game_variables();
    void load_skyboxes();
};

#endif
