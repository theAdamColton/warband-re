// Operation::run opcodes 700..899 (math & positions).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_math_pos.inc

case 702: // get trigger object position
    if (check_register_no((int)vals[0]))
        basic_game.position_registers[vals[0]] = cur_game->spawn_frame;
    break;

case 710: // get distance between positions
    if (check_register_no((int)vals[1]) && check_register_no((int)vals[2]))
    {
        rglVec3 d = basic_game.position_registers[vals[1]].o - basic_game.position_registers[vals[2]].o;
        float (*volatile sqrt_fn)(float) = sqrtf;
        float dist = sqrt_fn(d.x * d.x + d.y * d.y + d.z * d.z);
        set_param(local_variables, (long long)(dist * 100.0f));
    }
    else
        set_param(local_variables, 0);
    break;

case 711: // get distance between positions (integer metres)
    if (check_register_no((int)vals[1]) && check_register_no((int)vals[2]))
    {
        rglVec3 d = basic_game.position_registers[vals[1]].o - basic_game.position_registers[vals[2]].o;
        float (*volatile sqrt_fn)(float) = sqrtf;
        float dist = sqrt_fn(d.x * d.x + d.y * d.y + d.z * d.z);
        set_param(local_variables, (long long)dist);
    }
    else
        set_param(local_variables, 0);
    break;

case 712: // get squared distance between positions (scaled)
    if (check_register_no((int)vals[1]) && check_register_no((int)vals[2]))
    {
        rglVec3 d = basic_game.position_registers[vals[1]].o - basic_game.position_registers[vals[2]].o;
        float dist_sq = d.x * d.x + d.y * d.y + d.z * d.z;
        set_param(local_variables, (long long)(dist_sq * 100.0f));
    }
    else
        set_param(local_variables, 0);
    break;

case 713: // get squared distance between positions
    if (check_register_no((int)vals[1]) && check_register_no((int)vals[2]))
    {
        rglVec3 d = basic_game.position_registers[vals[1]].o - basic_game.position_registers[vals[2]].o;
        set_param(local_variables, (long long)(d.x * d.x + d.y * d.y + d.z * d.z));
    }
    else
        set_param(local_variables, 0);
    break;

case 715: // get squared distance between positions along z
    if (check_register_no((int)vals[1]) && check_register_no((int)vals[2]))
    {
        float dz = basic_game.position_registers[vals[1]].o.z -
                   basic_game.position_registers[vals[2]].o.z;
        set_param(local_variables, (long long)(dz * (dz * 100.0f)));
    }
    else
        set_param(local_variables, 0);
    break;
