// Operation::run opcodes 2000..2399 (strings & game state).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_str_game.inc

case 2061:
    cur_game->pad_164e0[0] = 1;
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

case 2222:
    res = (*(const int *)0x448f99c != 0);
    break;
