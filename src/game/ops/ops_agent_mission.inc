// Operation::run opcodes 1700..1999 (agents & missions).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_agent_mission.inc

case 1906: // mission field_d778 = value
    *(int *)((char *)cur_mission + 0xd778) = (int)vals[0];
    break;

case 1935: // reset mission timing flags
    *(char *)((char *)cur_game + 0x14484) = 1;
    *(char *)((char *)cur_game + 0x14485) = 0;
    break;

case 1936: // toggle mission timing flags
    *(char *)((char *)cur_game + 0x14485) = 1;
    *(char *)((char *)cur_game + 0x14484) = 0;
    break;

case 1930: // add reinforcements
    _ZN7Mission18add_reinforcementsEii(cur_mission, (int)vals[0], (int)vals[1]);
    break;

case 1920: // set agent id of troop
    *(int *)((char *)cur_mission + 0xd8e8) = cur_mission->get_agent_id_of_troop((int)vals[0]);
    break;

case 1912: // set game field_14470
    if ((unsigned long long)vals[0] <= 0x7f)
        *(int *)((char *)cur_game + 0x14470) = (int)vals[0];
    break;

case 1984: // mark tableau manager dirty when scenes exist
{
    long long diff = (long long)*(void ***)0x40f3f00 - (long long)*(void ***)0x40f3ef8;
    if ((diff >> 3) != 0)
        *(int *)0x40f3f10 = 1;
    break;
}

case 1910: // set current scene id after validation
{
    int scene_no = (int)vals[0];
    if (scene_no >= 0 && scene_no < *(int *)((char *)cur_game + 0x14210))
        *(int *)((char *)cur_game + 0x1446c) = scene_no;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Scene ID: %d", current_opcode,
                     scene_no);
        report_script_error(buf);
    }
    break;
}

case 1700: // get player agent number
    if (cur_mission != 0)
        set_param(local_variables, (long long)cur_mission->player_agent_no);
    break;

case 1782: // entry point active?
    if ((unsigned long long)vals[0] <= 0x7f && cur_mission != 0)
        res = *(char *)((char *)cur_mission + (long long)vals[0] * 0x138 + 0xbf8) != 0;
    break;

case 1985: // set current tableau scene field_550
{
    char *begin = *(char **)0x40f3ef8;
    char *end = *(char **)0x40f3f00;
    long long count = (end - begin) >> 3;
    if (count != 0)
        *(int *)(*(void **)(begin + (count - 1) * 8) + 0x550) = (int)vals[0];
    break;
}

case 1997: // set current tableau scene field_3f8
{
    char *begin = *(char **)0x40f3ef8;
    char *end = *(char **)0x40f3f00;
    long long count = (end - begin) >> 3;
    if (count != 0)
        *(int *)(*(void **)(begin + (count - 1) * 8) + 0x3f8) = (int)vals[0];
    break;
}
