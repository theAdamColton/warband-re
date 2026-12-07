// Operation::run opcodes 700..899 (math & positions).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_math_pos.inc

case 700: // copy position register
    if (check_register_no((int)vals[0]) && check_register_no((int)vals[1]))
        basic_game.position_registers[vals[0]] = basic_game.position_registers[vals[1]];
    break;

case 718: // copy position register rotation
    if (check_register_no((int)vals[0]) && check_register_no((int)vals[1]))
    {
        rglMatrix_frame &dst = basic_game.position_registers[vals[0]];
        const rglMatrix_frame &src = basic_game.position_registers[vals[1]];
        dst.rot_s = src.rot_s;
        dst.rot_f = src.rot_f;
        dst.rot_u = src.rot_u;
    }
    break;

case 719: // copy position register origin
    if (check_register_no((int)vals[0]) && check_register_no((int)vals[1]))
        basic_game.position_registers[vals[0]].o = basic_game.position_registers[vals[1]].o;
    break;

case 720: // move position register x
    if (check_register_no((int)vals[0]))
    {
        float amount = (float)vals[1] * 0.01f;
        rglMatrix_frame &frame = basic_game.position_registers[vals[0]];
        if (vals[2] != 0)
            frame.o.x += amount;
        else
        {
            frame.o.x += frame.rot_s.x * amount;
            frame.o.y += frame.rot_s.y * amount;
            frame.o.z += frame.rot_s.z * amount;
        }
    }
    break;

case 721: // move position register y
    if (check_register_no((int)vals[0]))
    {
        float amount = (float)vals[1] * 0.01f;
        rglMatrix_frame &frame = basic_game.position_registers[vals[0]];
        if (vals[2] != 0)
            frame.o.y += amount;
        else
        {
            frame.o.x += frame.rot_f.x * amount;
            frame.o.y += frame.rot_f.y * amount;
            frame.o.z += frame.rot_f.z * amount;
        }
    }
    break;

case 702: // get trigger object position
    if (check_register_no((int)vals[0]))
        basic_game.position_registers[vals[0]] = cur_game->spawn_frame;
    break;

case 707: // position can see position (scene line of sight)
    if (cur_mission != 0 && cur_mission->scene != 0 && check_register_no((int)vals[0]) &&
        check_register_no((int)vals[1]))
        res = cur_mission->scene->check_point_can_see_point(basic_game.position_registers[vals[0]].o,
                                                            basic_game.position_registers[vals[1]].o,
                                                            100000.0f, 0) != 0;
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

case 722: // move position register along up axis
    if (check_register_no((int)vals[0]))
    {
        float amount = (float)vals[1] * 0.01f;
        rglMatrix_frame &frame = basic_game.position_registers[vals[0]];
        if (vals[2] != 0)
            frame.o.z += amount;
        else
        {
            frame.o.x += frame.rot_u.x * amount;
            frame.o.y += frame.rot_u.y * amount;
            frame.o.z += frame.rot_u.z * amount;
        }
    }
    break;

case 723: // rotate position register about side axis
    if (check_register_no((int)vals[0]))
    {
        float angle = (float)vals[1] * 0.017453292f;
        basic_game.position_registers[vals[0]].rotate_about_side(angle);
    }
    break;

case 724: // rotate position register about forward axis
    if (check_register_no((int)vals[0]))
    {
        float angle = (float)vals[1] * 0.017453292f;
        basic_game.position_registers[vals[0]].rotate_about_forward(angle);
    }
    break;

case 728: // get position register z
    if (check_register_no((int)vals[1]))
    {
        float value = (float)basic_game.fixed_point_multiplier *
                      basic_game.position_registers[vals[1]].o.z;
        float floored = floorf(value);
        long long rounded = (long long)floored;
        if (!(value - floored <= 0.5f))
            ++rounded;
        set_param(local_variables, rounded);
    }
    break;

case 735: // get position register side axis x (scale x)
    if (check_register_no((int)vals[1]))
    {
        float value = (float)basic_game.fixed_point_multiplier *
                      basic_game.position_registers[vals[1]].rot_s.x;
        float floored = floorf(value);
        long long rounded = (long long)floored;
        if (!(value - floored <= 0.5f))
            ++rounded;
        set_param(local_variables, rounded);
    }
    break;

case 736: // get position register forward axis y (scale y)
    if (check_register_no((int)vals[1]))
    {
        float value = (float)basic_game.fixed_point_multiplier *
                      basic_game.position_registers[vals[1]].rot_f.y;
        float floored = floorf(value);
        long long rounded = (long long)floored;
        if (!(value - floored <= 0.5f))
            ++rounded;
        set_param(local_variables, rounded);
    }
    break;

case 737: // get position register up axis z (scale z)
    if (check_register_no((int)vals[1]))
    {
        float value = (float)basic_game.fixed_point_multiplier *
                      basic_game.position_registers[vals[1]].rot_u.z;
        float floored = floorf(value);
        long long rounded = (long long)floored;
        if (!(value - floored <= 0.5f))
            ++rounded;
        set_param(local_variables, rounded);
    }
    break;

case 729: // set position register x
    if (check_register_no((int)vals[0]))
        basic_game.position_registers[vals[0]].o.x =
            (float)vals[1] / (float)basic_game.fixed_point_multiplier;
    break;

case 730: // set position register y
    if (check_register_no((int)vals[0]))
        basic_game.position_registers[vals[0]].o.y =
            (float)vals[1] / (float)basic_game.fixed_point_multiplier;
    break;

case 731: // set position register z
    if (check_register_no((int)vals[0]))
        basic_game.position_registers[vals[0]].o.z =
            (float)vals[1] / (float)basic_game.fixed_point_multiplier;
    break;

case 744: // set position register scale x
    if (check_register_no((int)vals[0]))
        basic_game.position_registers[vals[0]].rot_s.x =
            (float)vals[1] / (float)basic_game.fixed_point_multiplier;
    break;

case 745: // set position register scale y
    if (check_register_no((int)vals[0]))
        basic_game.position_registers[vals[0]].rot_f.y =
            (float)vals[1] / (float)basic_game.fixed_point_multiplier;
    break;

case 746: // set position register scale z
    if (check_register_no((int)vals[0]))
        basic_game.position_registers[vals[0]].rot_u.z =
            (float)vals[1] / (float)basic_game.fixed_point_multiplier;
    break;

case 741: // normalize position register origin, store its former length (fixed point)
    if (check_register_no((int)vals[1]))
    {
        float length = basic_game.position_registers[vals[1]].o.normalize();
        float value = (float)basic_game.fixed_point_multiplier * length;
        float floored = floorf(value);
        long long rounded = (long long)floored;
        if (!(value - floored <= 0.5f))
            ++rounded;
        set_param(local_variables, rounded);
    }
    break;

case 738: // rotate position register about side axis (fixed point)
    if (check_register_no((int)vals[0]))
    {
        float angle = (float)vals[1] / (float)basic_game.fixed_point_multiplier * 0.017453292f;
        basic_game.position_registers[vals[0]].rotate_about_side(angle);
    }
    break;

case 739: // rotate position register about forward axis (fixed point)
    if (check_register_no((int)vals[0]) && check_register_no((int)vals[0]))
    {
        float angle = (float)vals[1] / (float)basic_game.fixed_point_multiplier * 0.017453292f;
        basic_game.position_registers[vals[0]].rotate_about_forward(angle);
    }
    break;

case 726: // get position register x
    if (check_register_no((int)vals[1]))
    {
        float value = (float)basic_game.fixed_point_multiplier *
                      basic_game.position_registers[vals[1]].o.x;
        float floored = floorf(value);
        long long rounded = (long long)floored;
        if (!(value - floored <= 0.5f))
            ++rounded;
        set_param(local_variables, rounded);
    }
    break;

case 727: // get position register y
    if (check_register_no((int)vals[1]))
    {
        float value = (float)basic_game.fixed_point_multiplier *
                      basic_game.position_registers[vals[1]].o.y;
        float floored = floorf(value);
        long long rounded = (long long)floored;
        if (!(value - floored <= 0.5f))
            ++rounded;
        set_param(local_variables, rounded);
    }
    break;
