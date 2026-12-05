// The game's control bindings (game_keys): each control is bound to a
// primary and a secondary key, tested against the engine's rgl_keys.

#ifndef WBRE_GAME_KEYS_H
#define WBRE_GAME_KEYS_H

#include "../src/rgl/rgl_keys.h"
#include "../src/rgl/rgl_snprintf.h"
#include "../src/rgl/rgl_string.h"
#include "basic_game.h"
#include "language_manager.h"

class Game_keys
{
  public:
    ~Game_keys() {}

    int keys[104][2]; // 0x0 per control: primary and secondary key (-1: none); 0x340 bytes

    bool clicked(int control) const
    {
        bool result = false;
        for (int i = 0; i < 2; i++)
            if (rgl_keys.clicked(keys[control][i]))
                result = true;
        return result;
    }

    void get_control_assignment(int control, rglString &result, bool &out)
    {
        if (keys[control][0] < 0)
        {
            result = language_manager.get_text(rglString("ui_no_key_assigned"));
            out = true;
        }
        else
        {
            result = rgl_keys.get_key_description(keys[control][0]);
            out = false;
        }
    }

    // WBRE_EQUIV _ZN9Game_keys26get_map_control_assignmentEiR9rglString: identical switch cases, key lookups and text fallbacks; GCC only orders the cold fixed-key blocks differently in the jump table (case 4->0xe0 etc. still map correctly)
    void get_map_control_assignment(int control, rglString &result)
    {
        switch (control)
        {
        case 0:
            if (keys[0][0] < 0)
                result = language_manager.get_text(rglString("ui_no_key_assigned"));
            else
                result = rgl_keys.get_key_description(keys[0][0]);
            break;
        case 1:
            if (keys[1][0] < 0)
                result = language_manager.get_text(rglString("ui_no_key_assigned"));
            else
                result = rgl_keys.get_key_description(keys[1][0]);
            break;
        case 2:
            if (keys[2][0] < 0)
                result = language_manager.get_text(rglString("ui_no_key_assigned"));
            else
                result = rgl_keys.get_key_description(keys[2][0]);
            break;
        case 3:
            if (keys[3][0] < 0)
                result = language_manager.get_text(rglString("ui_no_key_assigned"));
            else
                result = rgl_keys.get_key_description(keys[3][0]);
            break;
        case 4:
            result = rgl_keys.get_key_description(0xe0);
            break;
        case 5:
            result = rgl_keys.get_key_description(0xe1);
            break;
        case 6:
            result = rgl_keys.get_key_description(0x4e);
            break;
        case 7:
            result = rgl_keys.get_key_description(0x4a);
            break;
        case 8:
            result = rgl_keys.get_key_description(0x39);
            break;
        }
    }

    // WBRE_EQUIV _ZNK9Game_keys13save_controlsEv: identical calls, buffer contents and flush/close/error handling; GCC moves the inlined flush's fwrite block after the destructor cleanup and differs in branch layout/register allocation only
    void save_controls() const
    {
        rglOutput_binary_file_stream stream;
        char path[0x104];
        rgl_snprintf(path, sizeof path, "controls.dat");
        int size = sizeof path;
        basic_game._fill_local_application_filename(path, size);
        stream.open(path);
        size = 0x34;
        stream << size;
        for (int i = 0; i < 0x34; i++)
        {
            stream << keys[i][0];
            stream << keys[i][1];
        }
        if (stream.f_151)
        {
            if (stream.flush() == 0)
                fclose(stream.m_file);
            stream.f_150 = true;
            stream.f_151 = false;
        }
    }
};

extern Game_keys game_keys;

#endif
