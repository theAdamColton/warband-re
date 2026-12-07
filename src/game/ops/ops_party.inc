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

case 1251: // remove troop from site
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        *(int *)((char *)cur_game->troop_kinds + vals[0] * 0x1070 + 0x5f4) = 0;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
    }
    break;
}

case 1285: // set quest progression
{
    int quest_no = (int)vals[0];
    if (quest_no >= 0 && quest_no < *(int *)((char *)cur_game + 0x14220))
        *(unsigned char *)((char *)cur_game->quests + vals[0] * 0xda0 + 0x398) = (unsigned char)vals[1];
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Quest ID: %d", current_opcode,
                     quest_no);
        report_script_error(buf);
    }
    break;
}

case 1170: // reset price rates
    for (int i = 0; i < num_item_kinds; i++)
        item_kinds[i].field_d00 = 1.0f;
    break;

case 1266: // set mission time of day (scene-load trigger only)
    if (context == -0x13 && vals[0] >= 0)
        *(float *)((char *)cur_mission + 0xd8b0) = (float)(vals[0] % 24);
    break;

case 1276: // set faction color
{
    int faction_no = (int)vals[0];
    if (faction_no >= 0 && faction_no < *(int *)((char *)cur_game + 0x14200))
        *(int *)(cur_game->field_141f8 + vals[0] * 0xd48 + 0x13c) = (int)vals[1] | 0xff000000;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Faction ID: %d", current_opcode,
                     faction_no);
        report_script_error(buf);
    }
    break;
}

case 1171: // set price rate for item
{
    int item_no = (int)vals[0];
    if (item_no >= 0 && item_no < num_item_kinds)
        item_kinds[vals[0]].field_d00 = (float)vals[1] * 0.01f;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 1277: // get faction color
    if (((bool (*)(int))0x9de076)((int)vals[1]))
        set_param(local_variables, (long long) * (unsigned int *)(cur_game->field_141f8 + vals[1] * 0xd48 + 0x13c));
    break;

case 1109: // set faction tableau
    if (((bool (*)(int))0x9de076)((int)vals[0]) && ((bool (*)(int))0x9de4c2)((int)vals[1]))
        *(int *)(cur_game->field_141f8 + vals[0] * 0xd48 + 0xd40) = (int)vals[1];
    break;

case 1111: // set quest tableau
    if (((bool (*)(int))0x9ddf1b)((int)vals[0]) && ((bool (*)(int))0x9de4c2)((int)vals[1]))
        *(int *)((char *)cur_game->quests + vals[0] * 0xda0 + 0xd60) = (int)vals[1];
    break;

case 1108: // set troop tableau
    if (((bool (*)(int))0x9de0ec)((int)vals[0]) && ((bool (*)(int))0x9de4c2)((int)vals[1]))
        *(int *)((char *)cur_game->troop_kinds + vals[0] * 0x1070 + 0x1000) = (int)vals[1];
    break;

case 1110: // set party tableau
    if (check_party_no((int)vals[0]) && ((bool (*)(int))0x9de4c2)((int)vals[1]))
        *(int *)((char *)&cur_game->parties[(unsigned int)vals[0]] + 0x5df0) = (int)vals[1];
    break;

case 1250: // set troop packed field 0x5f4
    if (((bool (*)(int))0x9de0ec)((int)vals[0]))
        *(int *)((char *)cur_game->troop_kinds + vals[0] * 0x1070 + 0x5f4) =
            ((int)vals[2] << 16 & 0xff0000) | (int)vals[1];
    break;

case 1280: // start quest from troop
    if (((bool (*)(int))0x9ddf1b)((int)vals[0]) && vals[1] > 0 &&
        ((bool (*)(int))0x9de0ec)((int)vals[1]))
        cur_game->start_quest((int)vals[0], (int)vals[1]);
    break;

case 1172: // set price rate for item type
    for (int i = 0; i < num_item_kinds; i++)
    {
        if ((long long)(item_kinds[i].properties & 0xff) == vals[0])
            item_kinds[i].field_d00 = (float)vals[1] * 0.01f;
    }
    break;

case 1130: // set processed string register
    *(rglString *)0x40fda18 =
        basic_game.process_text(string_manager.get_string((int)vals[0], param_types[0]), false);
    break;

case 58:   // no-op (jumps straight to the epilogue)
case 473:  // no-op (jumps straight to the epilogue)
case 1004: // no-op (jumps straight to the epilogue)
case 1104: // no-op (jumps straight to the epilogue)
    break;

case 1263: // set site visitors
    if ((unsigned long long)vals[0] <= 0x7f)
    {
        std::deque<int> *visitors = reinterpret_cast<std::deque<int> *>(
            (char *)cur_game->sites + *(int *)0x44df0a0 * 0x8328 + vals[0] * 0xf8 + 0x3e8);
        if (vals[1] == -1)
        {
            while (!visitors->empty())
                visitors->pop_back();
        }
        else if (((bool (*)(int))0x9de0ec)((int)vals[1]))
        {
            visitors->emplace_back((int)vals[1]);
            *(int *)((char *)cur_game->sites + *(int *)0x44df0a0 * 0x8328 + vals[0] * 0xf8 + 0x4d8) =
                (int)vals[2];
            if (cur_mission)
            {
                for (int i = 0; i < 0x80; i++)
                    cur_mission->entry_spawned[i] = 0;
            }
        }
    }
    break;

case 1100: // create party from template at a party's position
    if (check_party_no((int)vals[0]) && ((bool (*)(int))0x9ddeac)((int)vals[1]))
    {
        rglVec2 pos;
        Party &party = cur_game->parties[(unsigned int)vals[0]];
        ((void (*)(Game *, rglVec2, float, rglVec2 &))0x105b130)(
            cur_game, *(rglVec2 *)&party.map_pos_x, 3.0f, pos);
        *(long long *)0x40f6420 = cur_game->create_party_from_template(pos, (int)vals[1]);
    }
    break;
