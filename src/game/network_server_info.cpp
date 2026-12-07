// Network_manager::get_server_info_event: the <ServerStats> XML block a
// server reports about itself.

#include "../../include/application.h"
#include "../../include/basic_game.h"
#include "../../include/game.h"
#include "../../include/script.h"
#include "../../include/mission.h"
#include "../../include/multiplayer_client_window.h"
#include "../../include/multiplayer_data.h"
#include "../../include/xml_string_util.h"

extern int compatible_module_version_no;
extern Multiplayer_data multiplayer_data;
extern "C" void *SteamGameServer();

void Network_manager::get_server_info_event(rglString &out)
{
    out.append(rglString("<ServerStats>\n"));
    append_to_string_with_xml_tag(out, rglString("Name"), multiplayer_data.server_name);
    append_to_string_with_xml_tag(out, rglString("ModuleName"), selected_module_name);
    append_to_string_with_xml_tag(out, rglString("MultiplayerVersionNo"), compatible_multiplayer_version_no);
    append_to_string_with_xml_tag(out, rglString("ModuleVersionNo"), compatible_module_version_no);
    append_to_string_with_xml_tag(out, rglString("MapID"), multiplayer_data.map_id);
    cur_game->run_game_script(37, multiplayer_data.map_id, 0);
    append_to_string_with_xml_tag(out, rglString("MapName"), basic_game.m_2cc0[0]);
    append_to_string_with_xml_tag(out, rglString("MapTypeID"), multiplayer_data.map_type_id);
    cur_game->run_game_script(38, multiplayer_data.map_type_id, 0);
    append_to_string_with_xml_tag(out, rglString("MapTypeName"), basic_game.m_2cc0[0]);
    append_to_string_with_xml_tag(out, rglString("NumberOfActivePlayers"),
                                  multiplayer_data.num_active_players);
    append_to_string_with_xml_tag(out, rglString("MaxNumberOfPlayers"), multiplayer_data.max_num_players);
    append_to_string_with_xml_tag(out, rglString("HasPassword"), multiplayer_data.password.get_length() > 0);
    append_to_string_with_xml_tag(out, rglString("IsDedicated"), false);
    if (use_steam && SteamGameServer())
        append_to_string_with_xml_tag(out, rglString("HasSteamAntiCheat"), true);
    else
        append_to_string_with_xml_tag(out, rglString("HasSteamAntiCheat"), false);
    int i = 0;
    do
    {
        basic_game.scratch = 0;
        {
            // Game hook 40 asks the map type's script for setting i.
            Game *game = cur_game;
            long long params[16];
            params[0] = multiplayer_data.map_type_id;
            params[1] = i;
            int trace =
                game->trace_scripts && script_manager.scripts[40].name.same_as(game->trace_script_name)
                    ? (40 << 16) | game->trace_flags
                    : -1;
            int num_params = 2;
            if (script_manager.game_scripts[40] >= 0)
                script_manager.scripts[script_manager.game_scripts[40]].statement_block.run_aux(
                    0x200000, 0, num_params, params, trace);
        }
        if (basic_game.scratch)
        {
            rglString name("ModuleSetting");
            name.append(i);
            append_to_string_with_xml_tag(out, name, basic_game.registers[0]);
        }
        i++;
    } while (basic_game.scratch);
    out.append(rglString("</ServerStats>"));
}
