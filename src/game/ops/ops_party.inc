// Operation::run opcodes 1100..1399 (quests, parties & factions).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_party.inc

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
