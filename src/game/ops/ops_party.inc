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

case 1281: // finish quest
{
    int quest_no = (int)vals[0];
    if (quest_no >= 0 && quest_no < *(int *)((char *)cur_game + 0x14220))
        cur_game->finish_quest(quest_no);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Quest ID: %d", current_opcode,
                     quest_no);
        report_script_error(buf);
    }
    break;
}

case 1282: // succeed quest
{
    int quest_no = (int)vals[0];
    if (quest_no >= 0 && quest_no < *(int *)((char *)cur_game + 0x14220))
        cur_game->succeed_quest(quest_no);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Quest ID: %d", current_opcode,
                     quest_no);
        report_script_error(buf);
    }
    break;
}

case 1283: // fail quest
{
    int quest_no = (int)vals[0];
    if (quest_no >= 0 && quest_no < *(int *)((char *)cur_game + 0x14220))
        _ZN4Game10fail_questEi(cur_game, quest_no);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Quest ID: %d", current_opcode,
                     quest_no);
        report_script_error(buf);
    }
    break;
}

case 1284: // cancel quest
{
    int quest_no = (int)vals[0];
    if (quest_no >= 0 && quest_no < *(int *)((char *)cur_game + 0x14220))
        cur_game->cancel_quest(quest_no);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Quest ID: %d", current_opcode,
                     quest_no);
        report_script_error(buf);
    }
    break;
}

case 1286: // conclude quest
{
    int quest_no = (int)vals[0];
    if (quest_no >= 0 && quest_no < *(int *)((char *)cur_game + 0x14220))
        _ZN4Game14conclude_questEi(cur_game, quest_no);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Quest ID: %d", current_opcode,
                     quest_no);
        report_script_error(buf);
    }
    break;
}

case 1320: // set current party
    if (check_party_no((int)vals[0]))
        *(int *)((char *)cur_game + 0x141dc) = (int)vals[0];
    break;

case 1123: // set first damage-rate pair (per mille)
    *(float *)0x20b5020 = (float)vals[0] / 1000.0f;
    *(float *)0x20b5024 = (float)vals[1] / 1000.0f;
    break;

case 1124: // set second damage-rate pair (per mille)
    *(float *)0x20b5028 = (float)vals[0] / 1000.0f;
    *(float *)0x20b502c = (float)vals[1] / 1000.0f;
    break;

case 1230: // disable party
    if (check_party_no((int)vals[0]))
        cur_game->parties[(unsigned int)vals[0]].flags |= 0x100;
    break;

case 1231: // enable party
    if (check_party_no((int)vals[0]))
        cur_game->parties[(unsigned int)vals[0]].flags &= ~0x100ull;
    break;

case 1300: // start encounter
    if (check_party_no((int)vals[0]))
        _ZN4Game15start_encounterEii(cur_game, cur_game->main_party, (int)vals[0]);
    break;

case 1261: // modify visitors at site
{
    int scene_no = (int)vals[0];
    if (scene_no >= 0 && scene_no < *(int *)((char *)cur_game + 0x14210))
        *(int *)0x44df0a0 = (int)vals[0];
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Scene ID: %d", current_opcode,
                     scene_no);
        report_script_error(buf);
    }
    break;
}
