// Operation::run opcodes 1100..1399 (quests, parties & factions).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_party.inc

case 1103: // set spawn radius
    *(float *)0x19dcd44 = (float)vals[0];
    break;

case 1126: // set tutorial message background
    if (vals[0] == 0)
        rgl_window_manager.m_tutorial_message_bg.clear();
    else
        _ZN17rglWindow_manager23set_tutorial_message_bgEP7rglMesh(
            &rgl_window_manager, rgl_rm.get_mesh(rglString("white_plane")));
    break;

case 1303: // select enemy
    if ((unsigned long long)vals[0] <= 1)
        _ZN12Meta_mission11select_sideEi(cur_meta_mission, 1 - (int)vals[0]);
    break;

case 1232: // remove party
    if (check_party_no((int)vals[0]))
        _ZN4Game12remove_partyEi(cur_game, (int)vals[0]);
    break;

case 1304: // set passage menu
    if ((int)vals[0] >= 0 && (int)vals[0] < *(int *)0x40f3e90)
        *(int *)0x40f5b24 = (int)vals[0];
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Menu ID: %d", current_opcode,
                     (int)vals[0]);
        report_script_error(buf);
    }
    break;

case 1305: // hide get-up animation
    *(char *)(cur_meta_mission + 0x21) = 0;
    break;

case 1307: // show get-up animation
    *(int *)(cur_meta_mission + 0x164) |= 1;
    break;

case 1301: // enable campaign map
    *(int *)((char *)cur_game + 0x76c) |= 1;
    break;

case 1302: // enable campaign map fog
    cur_game->field_774 |= 0x40;
    break;

case 1107: // set disable-zoom flag
    basic_game.m_81d0 = (vals[0] != 0);
    break;

case 1125: // set window flag 0x4e50
    *(bool *)((char *)&rgl_window_manager + 0x4e50) = (vals[0] != 0);
    break;
