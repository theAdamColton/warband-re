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

    // WBRE_EQUIV _ZN9Game_keys13load_controlsEv: same open/read/parse sequence (fcaseopen "rb", rgl_file_size + m_b.read_file, fclose, the 52-binding count check and the per-binding stream >> pairs) and the same default table at the same key offsets; codegen only - the target keeps the default block inlined at both failure sites (633B of duplicated stores plus its landing pads) while GCC 5.4 tail-merges them into one, and the base/derived vtable stores land in a different order
    void load_controls()
    {
        rglInput_binary_file_stream stream;
        char path[0x104];
        rgl_snprintf(path, sizeof path, "controls.dat");
        int size = sizeof path;
        basic_game._fill_local_application_filename(path, size);
        stream.m_a = path;
        stream.m_file = fcaseopen(path, "rb");
        if (stream.m_file == nullptr)
            stream.f_150 = true;
        else
        {
            stream.f_150 = false;
            stream.m_b.read_file(stream.m_file, rgl_file_size(stream.m_file));
            fclose(stream.m_file);
        }
        bool failed = stream.f_150;
        if (!failed)
        {
            int count = 0;
            stream >> count;
            if (count == 52)
            {
                for (int i = 0; i < 52; i++)
                    for (int j = 0; j < 2; j++)
                        stream >> keys[i][j];
            }
            else
                failed = true;
        }
        if (failed)
        {
            for (int i = 0; i < 52; i++)
            {
                keys[i][0] = -1;
                keys[i][1] = -1;
            }
            keys[0][0] = 0x11;
            keys[1][0] = 0x1f;
            keys[2][0] = 0x1e;
            keys[3][0] = 0x20;
            keys[4][0] = 0x21;
            keys[5][0] = 0x39;
            keys[49][0] = 0x2c;
            keys[6][0] = 0xe0;
            keys[7][0] = 0xe1;
            keys[8][0] = 0x12;
            keys[9][0] = 0x2d;
            keys[10][0] = 0x4f;
            keys[11][0] = 0x50;
            keys[12][0] = 0x51;
            keys[13][0] = 0x4b;
            keys[14][0] = 0xee;
            keys[15][0] = 0xef;
            keys[16][0] = 0x22;
            keys[17][0] = 0x2b;
            keys[18][0] = 0x0f;
            keys[19][0] = 0x2a;
            keys[20][0] = 0x29;
            keys[21][0] = 0x13;
            keys[22][0] = 0x0e;
            keys[23][0] = 0x3b;
            keys[24][0] = 0x3c;
            keys[25][0] = 0x3d;
            keys[26][0] = 0x3e;
            keys[27][0] = 0x3f;
            keys[28][0] = 0x40;
            keys[50][0] = 0x41;
            keys[51][0] = 0x42;
            keys[29][0] = 0x0b;
            keys[30][0] = 0x02;
            keys[31][0] = 0x03;
            keys[32][0] = 0x04;
            keys[33][0] = 0x05;
            keys[34][0] = 0x06;
            keys[35][0] = 0x07;
            keys[36][0] = 0x08;
            keys[37][0] = 0x09;
            keys[38][0] = 0x0a;
            keys[39][0] = 0x0d;
            keys[40][0] = 0x0c;
            keys[41][0] = 0x14;
            keys[42][0] = 0x15;
            keys[43][0] = 0x2e;
            keys[44][0] = 0x17;
            keys[45][0] = 0x19;
            keys[46][0] = 0x10;
            keys[47][0] = 0x26;
            keys[48][0] = 0x58;
            keys[6][1] = 0xfd;
            keys[7][1] = 0xfc;
            keys[4][1] = 0xf3;
            keys[8][1] = 0xf2;
            keys[5][1] = 0xf0;
            keys[18][1] = 0xf9;
            keys[16][1] = 0xf1;
            keys[9][1] = 0xf5;
            keys[14][1] = 0xfa;
            keys[15][1] = 0xfb;
            keys[21][1] = 0xff;
            keys[19][1] = 0xfe;
            keys[46][1] = 0xf4;
        }
        stream.f_150 = true;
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
    // Localised name of control `control` for the controls window.
    rglString get_control_description(int control)
    {
        rglString result("unknown");
        char buf[0x108];
        switch (control)
        {
        case 0:
            result = language_manager.get_text(rglString("ui_move_forward"));
            break;
        case 1:
            result = language_manager.get_text(rglString("ui_move_backward"));
            break;
        case 2:
            result = language_manager.get_text(rglString("ui_move_left"));
            break;
        case 3:
            result = language_manager.get_text(rglString("ui_move_right"));
            break;
        case 4:
            result = language_manager.get_text(rglString("ui_action"));
            break;
        case 5:
            result = language_manager.get_text(rglString("ui_jump"));
            break;
        case 49:
            result = language_manager.get_text(rglString("ui_crouch"));
            break;
        case 6:
            result = language_manager.get_text(rglString("ui_attack"));
            break;
        case 8:
            result = language_manager.get_text(rglString("ui_kick"));
            break;
        case 7:
            result = language_manager.get_text(rglString("ui_defend"));
            break;
        case 9:
            result = language_manager.get_text(rglString("ui_use_ranged_weapon_as_melee"));
            break;
        case 10:
            result = language_manager.get_text(rglString("ui_equip_weapon_1"));
            break;
        case 11:
            result = language_manager.get_text(rglString("ui_equip_weapon_2"));
            break;
        case 12:
            result = language_manager.get_text(rglString("ui_equip_weapon_3"));
            break;
        case 13:
            result = language_manager.get_text(rglString("ui_equip_weapon_4"));
            break;
        case 14:
            result = language_manager.get_text(rglString("ui_equip_next_weapon"));
            break;
        case 15:
            result = language_manager.get_text(rglString("ui_equip_next_shield"));
            break;
        case 16:
            result = language_manager.get_text(rglString("ui_drop_weapon"));
            break;
        case 17:
            result = language_manager.get_text(rglString("ui_sheath_weapon"));
            break;
        case 18:
            result = language_manager.get_text(rglString("ui_leave_location_retreat"));
            break;
        case 19:
            result = language_manager.get_text(rglString("ui_zoom"));
            break;
        case 20:
            result = language_manager.get_text(rglString("ui_view_outfit"));
            break;
        case 21:
            result = language_manager.get_text(rglString("ui_toggle_first_person_view"));
            break;
        case 43:
            result = language_manager.get_text(rglString("ui_character_window"));
            break;
        case 44:
            result = language_manager.get_text(rglString("ui_inventory_window"));
            break;
        case 45:
            result = language_manager.get_text(rglString("ui_party_window"));
            break;
        case 46:
            result = language_manager.get_text(rglString("ui_quests_window"));
            break;
        case 47:
            result = language_manager.get_text(rglString("ui_game_log_window"));
            break;
        case 22:
            result = language_manager.get_text(rglString("ui_view_orders"));
            break;
        case 23:
            result = language_manager.get_text(rglString("ui_order_1"));
            break;
        case 24:
            result = language_manager.get_text(rglString("ui_order_2"));
            break;
        case 25:
            result = language_manager.get_text(rglString("ui_order_3"));
            break;
        case 26:
            result = language_manager.get_text(rglString("ui_order_4"));
            break;
        case 27:
            result = language_manager.get_text(rglString("ui_order_5"));
            break;
        case 28:
            result = language_manager.get_text(rglString("ui_order_6"));
            break;
        case 50:
            result = language_manager.get_text(rglString("ui_order_7"));
            break;
        case 51:
            result = language_manager.get_text(rglString("ui_order_8"));
            break;
        case 29:
            result = language_manager.get_text(rglString("ui_everyone_control"));
            break;
        case 30:
            rgl_snprintf(buf, 0x100, language_manager.get_text(rglString("ui_group_value_control")).char_p(),
                         1);
            result = buf;
            break;
        case 31:
            rgl_snprintf(buf, 0x100, language_manager.get_text(rglString("ui_group_value_control")).char_p(),
                         2);
            result = buf;
            break;
        case 32:
            rgl_snprintf(buf, 0x100, language_manager.get_text(rglString("ui_group_value_control")).char_p(),
                         3);
            result = buf;
            break;
        case 33:
            rgl_snprintf(buf, 0x100, language_manager.get_text(rglString("ui_group_value_control")).char_p(),
                         4);
            result = buf;
            break;
        case 34:
            rgl_snprintf(buf, 0x100, language_manager.get_text(rglString("ui_group_value_control")).char_p(),
                         5);
            result = buf;
            break;
        case 35:
            rgl_snprintf(buf, 0x100, language_manager.get_text(rglString("ui_group_value_control")).char_p(),
                         6);
            result = buf;
            break;
        case 36:
            rgl_snprintf(buf, 0x100, language_manager.get_text(rglString("ui_group_value_control")).char_p(),
                         7);
            result = buf;
            break;
        case 37:
            rgl_snprintf(buf, 0x100, language_manager.get_text(rglString("ui_group_value_control")).char_p(),
                         8);
            result = buf;
            break;
        case 38:
            rgl_snprintf(buf, 0x100, language_manager.get_text(rglString("ui_group_value_control")).char_p(),
                         9);
            result = buf;
            break;
        case 40:
            result = language_manager.get_text(rglString("ui_everyone_around_control"));
            break;
        case 39:
            result = language_manager.get_text(rglString("ui_others_control"));
            break;
        case 41:
            result = language_manager.get_text(rglString("ui_multiplayer_message_all"));
            break;
        case 42:
            result = language_manager.get_text(rglString("ui_multiplayer_message_team"));
            break;
        case 48:
            result = language_manager.get_text(rglString("ui_quick_save"));
            break;
        }
        return result;
    }
};

extern Game_keys game_keys;

#endif
