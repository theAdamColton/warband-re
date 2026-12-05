// Operation::run opcodes 2000..2399 (strings & game state).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_str_game.inc

case 2061:
    cur_game->pad_164e0[0] = 1;
    break;

case 2018:
    if (cur_mission)
        *(int *)((char *)cur_mission + 0xdb88) = -1;
    break;

case 2020:
    cur_game->field_198ac = (int)vals[0];
    break;

case 2021:
    *(int *)((char *)cur_game + 0x198a8) = (int)vals[0];
    break;

case 2071:
    set_param(local_variables, *(const long long *)0x40f6320);
    break;

case 2072:
    set_param(local_variables, *(const long long *)0x40f6328);
    break;

case 2073:
    set_param(local_variables, *(const long long *)0x40f6330);
    break;

case 2075:
    *(long long *)0x40f6360 = vals[0];
    break;

case 2124:
    if (vals[0] > 0)
        *(int *)0x40f6368 = (int)vals[0];
    break;

case 2133:
    set_param(local_variables, vals[1]);
    break;

case 2222:
    res = (*(const int *)0x448f99c != 0);
    break;

case 2008:
    if (cur_mission)
        cur_mission->cam_color_source = (int)vals[0];
    break;

case 2154:
    set_param(local_variables, 0xa);
    break;

case 2155:
    set_param(local_variables, 0xa);
    break;

case 2375:
    *(long long *)((char *)cur_mission + 0xcd58) = rgl_cur_msec[*(int *)((char *)cur_mission + 0xcd50)];
    break;

case 2376:
    *(long long *)((char *)cur_mission + 0xcd68) = rgl_cur_msec[*(int *)((char *)cur_mission + 0xcd60)];
    break;

case 2377:
    *(long long *)((char *)cur_mission + 0xcd78) = rgl_cur_msec[*(int *)((char *)cur_mission + 0xcd70)];
    break;
