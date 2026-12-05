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
