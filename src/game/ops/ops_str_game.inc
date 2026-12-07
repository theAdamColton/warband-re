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

case 2126: // store_pow (fixed point, rounded)
{
    float fpm = (float)basic_game.fixed_point_multiplier;
    float value = powf((float)vals[1] / fpm, (float)vals[2] / fpm) * (float)basic_game.fixed_point_multiplier;
    float floored = floorf(value);
    long long rounded = (long long)floored;
    if (!(value - floored <= 0.5f))
        ++rounded;
    set_param(local_variables, rounded);
    break;
}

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

case 2001:
    if (cur_mission)
    {
        char *mission = (char *)cur_mission;
        int mode = (int)vals[0];
        if (mode < 0)
            mode = 0;
        else if (mode > 1)
        {
            mode = 1;
            *(float *)(mission + 0xdb74) = 0.0f;
        }
        *(int *)(mission + 0xdae4) = mode;
        if (mode == 0)
        {
            if (vals[1] > 0)
            {
                *(rglMatrix_frame *)(mission + 0xdb28) =
                    ((rglMatrix_frame (*)(Mission *))0x105c070)(cur_mission);
                float from = *(float *)(mission + 0xdb6c);
                float to = *(float *)(mission + 0xdb70);
                float duration = *(float *)(mission + 0xdb74);
                float blend = from;
                if (duration > 0.0f)
                {
                    float t = (float)((long long)rgl_cur_msec[*(int *)(mission + 0xdb78)] -
                                      (long long)*(unsigned long *)(mission + 0xdb80)) /
                              100000.0f / duration;
                    blend = to;
                    if (t < 1.0f)
                        blend = (1.0f - t) * from + t * to;
                }
                *(float *)(mission + 0xdb70) = blend;
                *(int *)(mission + 0xdb90) = 0;
                *(unsigned long *)(mission + 0xdb80) =
                    (unsigned long)rgl_cur_msec[*(int *)(mission + 0xdb78)];
                *(float *)(mission + 0xdb74) = (float)vals[1] * 0.001f;
                if (vals[2] > 0)
                    *(int *)(mission + 0xdb90) = (int)vals[2];
            }
            else
                *(float *)(mission + 0xdb74) = 0.0f;
        }
    }
    break;

case 2154:
    set_param(local_variables, 0xa);
    break;

case 2155:
    set_param(local_variables, 0xa);
    break;

case 2365: // store mission timer a in milliseconds (rounded)
{
    float value = (float)(long long)(rgl_cur_msec[*(int *)((char *)cur_mission + 0xcd50)] -
                                     *(long long *)((char *)cur_mission + 0xcd58)) /
                  100000.0f * 1000.0f;
    float floored = floorf(value);
    long long rounded = (long long)floored;
    if (!(value - floored <= 0.5f))
        ++rounded;
    set_param(local_variables, rounded);
    break;
}

case 2366: // store mission timer b in milliseconds (rounded)
{
    float value = (float)(long long)(rgl_cur_msec[*(int *)((char *)cur_mission + 0xcd60)] -
                                     *(long long *)((char *)cur_mission + 0xcd68)) /
                  100000.0f * 1000.0f;
    float floored = floorf(value);
    long long rounded = (long long)floored;
    if (!(value - floored <= 0.5f))
        ++rounded;
    set_param(local_variables, rounded);
    break;
}

case 2367: // store mission timer c in milliseconds (rounded)
{
    float value = (float)(long long)(rgl_cur_msec[*(int *)((char *)cur_mission + 0xcd70)] -
                                     *(long long *)((char *)cur_mission + 0xcd78)) /
                  100000.0f * 1000.0f;
    float floored = floorf(value);
    long long rounded = (long long)floored;
    if (!(value - floored <= 0.5f))
        ++rounded;
    set_param(local_variables, rounded);
    break;
}

case 2370: // store mission timer a in seconds (rounded)
{
    float value = (float)(long long)(rgl_cur_msec[*(int *)((char *)cur_mission + 0xcd50)] -
                                     *(long long *)((char *)cur_mission + 0xcd58)) /
                  100000.0f;
    float floored = floorf(value);
    long long rounded = (long long)floored;
    if (!(value - floored <= 0.5f))
        ++rounded;
    set_param(local_variables, rounded);
    break;
}

case 2371: // store mission timer b in seconds (rounded)
{
    float value = (float)(long long)(rgl_cur_msec[*(int *)((char *)cur_mission + 0xcd60)] -
                                     *(long long *)((char *)cur_mission + 0xcd68)) /
                  100000.0f;
    float floored = floorf(value);
    long long rounded = (long long)floored;
    if (!(value - floored <= 0.5f))
        ++rounded;
    set_param(local_variables, rounded);
    break;
}

case 2372: // store mission timer c in seconds (rounded)
{
    float value = (float)(long long)(rgl_cur_msec[*(int *)((char *)cur_mission + 0xcd70)] -
                                     *(long long *)((char *)cur_mission + 0xcd78)) /
                  100000.0f;
    float floored = floorf(value);
    long long rounded = (long long)floored;
    if (!(value - floored <= 0.5f))
        ++rounded;
    set_param(local_variables, rounded);
    break;
}

case 2099: // set agent field_91ec (percent)
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no) && vals[1] >= 0)
        cur_mission->agents[(unsigned int)vals[0]].field_91ec = (float)vals[1] * 0.01f;
    break;
}

case 2067: // store agent speed multiplier (percent)
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)(int)(100.0f * cur_mission->agents[(unsigned int)vals[1]].speed_multiplier));
    break;
}

case 2069: // store agent field_91fc (percent)
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)(int)(100.0f * cur_mission->agents[(unsigned int)vals[1]].field_91fc));
    break;
}

case 2068: // store agent field_91f8 (percent)
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)(int)(100.0f * cur_mission->agents[(unsigned int)vals[1]].field_91f8));
    break;
}

case 2066: // store agent field_91f0 (percent)
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)(int)(100.0f * cur_mission->agents[(unsigned int)vals[1]].field_91f0));
    break;
}

case 2091: // set agent field_91e8 (percent)
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no) && vals[1] >= 0)
        cur_mission->agents[(unsigned int)vals[0]].field_91e8 = (float)vals[1] * 0.01f;
    break;
}

case 2065: // store agent field_91e8 (percent)
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)(int)(100.0f * cur_mission->agents[(unsigned int)vals[1]].field_91e8));
    break;
}

case 2199: // store conversation agent (searched by troop for heroes or when unset)
{
    int troop_no = conversation_man.non_utterer_id;
    int agent_no;
    if (!(cur_game->troop_kinds[troop_no].flags & 0x10) && conversation_man.field_1c != -1)
        agent_no = conversation_man.field_1c;
    else
    {
        agent_no = -1;
        rglStable_vector<Agent> &agents = cur_mission->agents;
        for (int id = agents.first(); id < agents.num; agents.next(id))
            if (agents[id].troop_no == troop_no)
                agent_no = id;
    }
    set_param(local_variables, (long long)agent_no);
    break;
}

case 2321: // str_store_string_reg processed
    if (check_register_no((int)vals[0]) && check_register_no((int)vals[1]))
        basic_game.m_2cc0[vals[0]] = basic_game.process_text(basic_game.m_2cc0[vals[1]], false);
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

case 2382:
    set_param(local_variables, 0);
    break;

case 2379:
    if (cur_mission)
        cur_mission->battle_started = (vals[0] != 0);
    break;

case 2105:
    set_param(local_variables, vals[0] + vals[1]);
    break;

case 2200:
    set_param(local_variables, (long long)*(const int *)((const char *)&conversation_man + 0x14));
    break;

case 2197:
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        basic_game.conv_script_result = troop_no;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
    }
    break;
}

case 2070:
{
    long long index = vals[1];
    if (index >= 1 && index <= 8)
        set_param(local_variables, basic_game.trigger_params[index - 1]);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Trigger Parameter ID: %d",
                     current_opcode, (int)index);
        report_script_error(buf);
    }
    break;
}

case 2106:
    set_param(local_variables, vals[0] - vals[1]);
    break;

case 2114:
    set_param(local_variables, vals[0] | vals[1]);
    break;

case 2115:
    set_param(local_variables, vals[0] & vals[1]);
    break;

case 2116:
    set_param(local_variables, vals[1] | vals[2]);
    break;

case 2117:
    set_param(local_variables, vals[1] & vals[2]);
    break;

case 2120:
    set_param(local_variables, vals[2] + vals[1]);
    break;

case 2121:
    set_param(local_variables, vals[1] - vals[2]);
    break;

case 2202:
    set_param(local_variables, (long long)cur_game->field_141b8);
    break;

case 2203:
    set_param(local_variables, (long long)cur_game->field_141bc);
    break;

case 2211:
    set_param(local_variables, (long long)cur_mission->scene_no);
    break;

case 2270:
    set_param(local_variables, (long long)*(const int *)((const char *)cur_game + 0x14498));
    break;

case 2272:
    set_param(local_variables, (long long)*(const int *)((const char *)cur_game + 0x1449c));
    break;

case 2100:
    set_param(local_variables, vals[0] << vals[1]);
    break;

case 2101:
    set_param(local_variables, vals[0] >> vals[1]);
    break;

case 2107:
    set_param(local_variables, vals[0] * vals[1]);
    break;

case 2108:
    if (vals[1] != 0)
        set_param(local_variables, vals[0] / vals[1]);
    else
    {
        set_param(local_variables, 40000000);
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING : Division by zero");
        report_script_error(buf);
    }
    break;

case 2109:
    if (vals[1] != 0)
        set_param(local_variables, vals[0] % vals[1]);
    break;

case 2119:
    if (vals[2] > 0)
        set_param(local_variables, vals[1] % vals[2]);
    break;

case 2122:
    set_param(local_variables, vals[1] * vals[2]);
    break;

case 2127: // store sin of an angle in degrees (fixed point, rounded)
{
    float fpm = (float)basic_game.fixed_point_multiplier;
    float value = sinf((float)vals[1] * 0.017453292f / fpm) * fpm;
    float floored = floorf(value);
    long long rounded = (long long)floored;
    if (!(value - floored <= 0.5f))
        ++rounded;
    set_param(local_variables, rounded);
    break;
}

case 2128: // store cos of an angle in degrees (fixed point, rounded)
{
    float fpm = (float)basic_game.fixed_point_multiplier;
    float value = cosf((float)vals[1] * 0.017453292f / fpm) * fpm;
    float floored = floorf(value);
    long long rounded = (long long)floored;
    if (!(value - floored <= 0.5f))
        ++rounded;
    set_param(local_variables, rounded);
    break;
}

case 2129: // store tan of an angle in degrees (fixed point, rounded)
{
    float fpm = (float)basic_game.fixed_point_multiplier;
    float value = tanf((float)vals[1] * 0.017453292f / fpm) * fpm;
    float floored = floorf(value);
    long long rounded = (long long)floored;
    if (!(value - floored <= 0.5f))
        ++rounded;
    set_param(local_variables, rounded);
    break;
}

case 2130:
    set_param(local_variables, (long long)*(const int *)0x40f6368 * vals[0]);
    break;

case 2381:
    set_param(local_variables, (long long)cur_mission->compute_normalized_count(0));
    break;

case 2393:
{
    void *material = *(void **)0x40ff1e0;
    if (material)
    {
        void *texture = *(void **)((char *)material + 0x170);
        if (texture)
            *(int *)((char *)texture + 0x110) = -1;
    }
    break;
}

case 2318:
{
    bool check_register_no(int reg_no); // 0x1029b40
    if (check_register_no((int)vals[0]))
        res = basic_game.m_2cc0[vals[0]].length == 0;
    break;
}

case 2220:
    set_param(local_variables,
              (long long)(int)((float)*(const int *)0x40f6368 *
                               *(const float *)((char *)cur_mission + 0x428)));
    break;

case 2221:
    *(float *)((char *)cur_mission + 0x428) =
        (float)vals[0] / (float)*(const int *)0x40f6368;
    break;

case 2380:
    set_param(local_variables, (long long)cur_mission->compute_normalized_count(1));
    break;

case 2385:
    if (vals[1] < 0 || vals[1] > 7)
        set_param(local_variables, 0);
    else
        set_param(local_variables, (long long)cur_mission->compute_normalized_count((int)vals[1]));
    break;

case 2360:
{
    int team = -1;
    const int *count = (const int *)((const char *)cur_mission + 0xcc7c);
    for (int i = 0; i < 8; ++i)
    {
        if (*count > 0)
            team = i;
        count = (const int *)((const char *)count + 0x18);
    }
    set_param(local_variables, (long long)team);
    break;
}

case 2386:
{
    int id = (int)vals[0];
    if (id < 0 || id >= num_game_postfx_params)
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Postfx_param ID: %d",
                     current_opcode, id);
        report_script_error(buf);
    }
    else
        change_selected_postfx(&game_postfx_params[id]);
    break;
}

case 2110:
{
    int a = (int)vals[0];
    int b = (int)vals[1];
    set_param(local_variables, (long long)(a < b ? a : b));
    break;
}

case 2111:
{
    int a = (int)vals[0];
    int b = (int)vals[1];
    set_param(local_variables, (long long)(a > b ? a : b));
    break;
}

case 2205:
if (check_party_no((int)vals[0]))
    cur_game->field_141b8 = (int)vals[0];
break;

case 2251:
set_param(local_variables, (long long)_ZN4Game16get_random_troopEib(cur_game, (int)vals[1], false));
break;

case 2198:
{
    int agent_no = (int)vals[0];
    bool valid = false;
    if (cur_mission != 0 && agent_no >= 0 && agent_no < *(int *)((char *)cur_mission + 0xc))
    {
        long chunk = *(long *)(*(long *)((char *)cur_mission + 0x28) + (long)(agent_no >> 4) * 8);
        valid = *(int *)(chunk + (long)(agent_no & 0xf) * 0x94c0 + 8) != 0;
    }
    if (!valid)
        valid = ((bool (*)(int *))0x9de553)(&agent_no);
    if (valid)
        *(int *)((char *)&conversation_man + 0x20) = (int)vals[0];
    break;
}

case 2040:
{
    Window_change_info info = {1, -1};
    _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_((char *)cur_game + 0x818,
                                                                         &info);
    break;
}

case 2043: // open a window for a party (vals[0] selects the kind)
    if (check_party_no((int)vals[1]))
    {
        cur_game->field_14478 = cur_game->field_141b8;
        if (vals[1] > 0)
            cur_game->field_14478 = (int)vals[1];
        Window_change_info info = {vals[0] != 0 ? 6 : 5, -1};
        _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_((char *)cur_game + 0x818,
                                                                             &info);
    }
    break;

case 2044:
{
    Window_change_info info = {9, -1};
    _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_((char *)cur_game + 0x818,
                                                                         &info);
    break;
}

case 2045:
{
    Window_change_info info = {10, -1};
    _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_((char *)cur_game + 0x818,
                                                                         &info);
    break;
}

case 2047:
{
    Window_change_info info = {12, -1};
    _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_((char *)cur_game + 0x818,
                                                                         &info);
    break;
}

case 2048:
{
    Window_change_info info = {13, -1};
    _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_((char *)cur_game + 0x818,
                                                                         &info);
    break;
}

case 2052:
{
    Window_change_info info = {17, -1};
    _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_((char *)cur_game + 0x818,
                                                                         &info);
    break;
}

case 2057:
{
    Window_change_info info = {19, -1};
    _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_((char *)cur_game + 0x818,
                                                                         &info);
    break;
}

case 2058:
{
    Window_change_info info = {20, -1};
    _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_((char *)cur_game + 0x818,
                                                                         &info);
    break;
}

case 2113:
{
    long long a = vals[0];
    set_param(local_variables, a < 0 ? -a : a);
    break;
}

case 2252:
    set_param(local_variables,
              (long long)_ZN4Game16get_random_troopEib(cur_game, (int)vals[1], true));
    break;

case 2019:
    if (cur_mission)
    {
        cur_mission->cam_lerp_timer_type = (int)vals[0];
        cur_mission->cam_lerp_start_msec = rgl_cur_msec[cur_mission->cam_lerp_timer_index];
    }
    break;

case 2006:
    if (basic_game.mode && cur_mission)
        *(bool *)((char *)cur_mission + 0xdbcc) = vals[0] != 0;
    break;

case 2319:
    if (check_register_no((int)vals[0]))
        basic_game.m_2cc0[vals[0]].clear();
    break;

case 2351:
    if (check_register_no((int)vals[0]))
        basic_game.m_2cc0[vals[0]] = *(const rglString *)0x40f3348;
    break;

case 2352:
    if (check_register_no((int)vals[0]))
        basic_game.m_2cc0[vals[0]] = *(const rglString *)0x40f3180;
    break;

case 2353:
    if (check_register_no((int)vals[0]))
        basic_game.m_2cc0[vals[0]] = *(const rglString *)0x3117e78;
    break;

case 2167:
    set_param(local_variables,
              (long long)_ZN4Game29count_item_instances_on_troopEiib(cur_game, -1, (int)vals[1], false));
    break;

case 2160:
    set_param(local_variables,
              (long long)_ZN4Game21count_troops_in_partyEiib(cur_game, (int)vals[1], (int)vals[2], false));
    break;

case 2131:
    set_param(local_variables, vals[0] / (long long)*(const int *)0x40f6368);
    break;

case 2161:
    set_param(local_variables,
              (long long)_ZN4Game21count_troops_in_partyEiib(cur_game, (int)vals[1], (int)vals[2], true));
    break;

case 2165:
    set_param(local_variables,
              (long long)_ZN4Game29count_item_instances_on_troopEiib(cur_game, (int)vals[1], (int)vals[2], true));
    break;

case 2257:
    set_param(local_variables,
              (long long)((int (*)(Game *, int, int, int, int))0x105a490)(cur_game, 1, -1, -1, -1));
    break;

case 2261:
    set_param(local_variables,
              (long long)*(const int *)((const char *)cur_game->quests + vals[1] * 0xda0 + 0xd70));
    break;

case 2262:
    set_param(local_variables,
              (long long)*(const int *)((const char *)cur_game->quests + vals[1] * 0xda0 + 0xd6c));
    break;

case 2053:
{
    bool valid = true;
    int id = (int)vals[1];
    switch (vals[0])
    {
    case 0:
        goto done_2053;
    case 1:
        if (id < 0 || id >= *(int *)((char *)cur_game + 0x141b0))
        {
            char buf[512];
            rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d",
                         current_opcode, id);
            report_script_error(buf);
            valid = false;
        }
        break;
    case 2:
        if (id < 0 || id >= *(int *)((char *)cur_game + 0x14200))
        {
            char buf[512];
            rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Faction ID: %d",
                         current_opcode, id);
            report_script_error(buf);
            valid = false;
        }
        break;
    case 3:
        if (!check_party_no(id))
            valid = false;
        break;
    case 4:
        if (id < 0 || id >= *(int *)((char *)cur_game + 0x14220))
        {
            char buf[512];
            rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Quest ID: %d",
                         current_opcode, id);
            report_script_error(buf);
            valid = false;
        }
        break;
    case 5:
        if (id < 0 || id >= *(int *)((char *)cur_game + 0x14230))
        {
            char buf[512];
            rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Info_page ID: %d",
                         current_opcode, id);
            report_script_error(buf);
            valid = false;
        }
        break;
    default:
        goto done_2053;
    }
    if (valid)
    {
        Window_change_info info = {0x10, -1};
        _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_(
            (char *)cur_game + 0x818, &info);
        *(int *)((char *)cur_game + 0x1447c) = (int)vals[0];
        *(int *)((char *)cur_game + 0x14480) = (int)vals[1];
    }
done_2053:
    break;
}

case 2201:
{
    int partner = *(const int *)((const char *)&conversation_man + 0x14);
    set_param(local_variables, (long long)cur_game->troop_kinds[partner].f_284);
    break;
}

case 2258:
    set_param(local_variables,
              (long long)((int (*)(Game *, int, int, int, int))0x105a490)(cur_game, 2, 3, 4, -1));
    break;

case 2259:
    set_param(local_variables,
              (long long)((int (*)(Game *, int, int, int, int))0x105a490)(cur_game, 0xc, 0xd, 0xe, -1));
    break;

case 2046:
{
    *(int *)((char *)cur_game + 0x14468) = (int)vals[0];
    Window_change_info info = {0xb, -1};
    _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_(
        (char *)cur_game + 0x818, &info);
    break;
}

case 2112:
{
    int v = (int)vals[0];
    int lo = (int)vals[1];
    int hi = (int)vals[2];
    int r;
    if (v < lo)
        r = lo;
    else if (v >= hi)
        r = hi - 1;
    else
        r = v;
    set_param(local_variables, (long long)r);
    break;
}

case 2273:
{
    float t = fmodf((float)(long)rgl_cur_msec[1] / 100000.0f, 24.0f);
    res = !(4.0f <= t && t < 20.0f);
    break;
}

case 2014:
    if (cur_mission)
    {
        int v = (int)vals[0];
        if (v < 10)
            v = 10;
        else if (v > 0x95)
            v = 0x95;
        *(int *)((char *)cur_mission + 0xdb74) = 0;
        *(float *)((char *)cur_mission + 0xdb6c) = (float)v;
    }
    break;

case 2123:
    if (vals[2] == 0)
    {
        set_param(local_variables, 0x2625a00);
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING : Division by zero");
        report_script_error(buf);
    }
    else
        set_param(local_variables, vals[1] / vals[2]);
    break;

case 2231:
{
    int troop_no = (int)vals[1];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        set_param(local_variables, (long long)cur_game->get_troop_join_cost(troop_no));
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
    }
    break;
}

case 2300:
{
    extern char *party_templates;
    long long value = 0;
    int template_no = (int)vals[1];
    if (template_no >= 0 && template_no < *(const int *)0x2101680)
        value = (long long)*(const int *)((const char *)party_templates + vals[1] * 0x1c8 + 0x144);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Party Template ID: %d",
                     current_opcode, template_no);
        report_script_error(buf);
    }
    set_param(local_variables, value);
    break;
}

case 2301:
{
    extern char *party_templates;
    long long value = 0;
    int template_no = (int)vals[1];
    if (template_no >= 0 && template_no < *(const int *)0x2101680)
        value = (long long)*(const int *)((const char *)party_templates + vals[1] * 0x1c8 + 0x148);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Party Template ID: %d",
                     current_opcode, template_no);
        report_script_error(buf);
    }
    set_param(local_variables, value);
    break;
}

case 2302:
{
    extern char *party_templates;
    long long value = 0;
    int template_no = (int)vals[1];
    if (template_no >= 0 && template_no < *(const int *)0x2101680)
        value = (long long)*(const int *)((const char *)party_templates + vals[1] * 0x1c8 + 0x14c);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Party Template ID: %d",
                     current_opcode, template_no);
        report_script_error(buf);
    }
    set_param(local_variables, value);
    break;
}

case 2149: // store_troop_gold
{
    int troop_no = (int)vals[1];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        set_param(local_variables, (long long)cur_game->troop_kinds[vals[1]].gold);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
    }
    break;
}

case 2230: // store_item_value
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].value);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d",
                     current_opcode, item_no);
        report_script_error(buf);
    }
    break;
}

case 2389:
{
    if (check_register_no((int)vals[0]))
        *(int *)((char *)cur_game + 0x1a4) = (int)vals[0];
    if (check_register_no((int)vals[1]))
        *(int *)((char *)cur_game + 0x1a0) = (int)vals[1];
    break;
}

case 2017: // mission_cam_set_target_agent
{
    if (cur_mission)
    {
        int agent_no = (int)vals[0];
        bool valid = false;
        if (agent_no >= 0 && agent_no < *(int *)((char *)cur_mission + 0xc))
        {
            long chunk = *(long *)(*(long *)((char *)cur_mission + 0x28) + (long)(agent_no >> 4) * 8);
            valid = *(int *)(chunk + (long)(agent_no & 0xf) * 0x94c0 + 8) != 0;
        }
        if (!valid)
            valid = ((bool (*)(int *))0x9de553)(&agent_no);
        if (valid)
        {
            *(int *)((char *)cur_mission + 0xdb88) = (int)vals[0];
            *(int *)((char *)cur_mission + 0xdb8c) = (int)vals[1];
        }
    }
    break;
}

case 2294: // get_party_ai_current_object
    if (check_party_no((int)vals[1]))
        set_param(local_variables, (long long)cur_game->parties[(unsigned int)vals[1]].behavior_target);
    break;

case 2171: // store_character_level
{
    int troop_no = (int)vals[1];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        set_param(local_variables, (long long)cur_game->troop_kinds[vals[1]].level);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
    }
    break;
}

case 2041:
{
    if (((bool (*)(int))0x9de0ec)((int)vals[0]))
    {
        *(int *)((char *)cur_game + 0x14468) = (int)vals[0];
        Window_change_info info = {2, -1};
        _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_(
            (char *)cur_game + 0x818, &info);
    }
    break;
}

case 2042:
{
    if (((bool (*)(int))0x9de0ec)((int)vals[0]))
    {
        *(int *)((char *)cur_game + 0x14468) = (int)vals[0];
        Window_change_info info = {4, -1};
        _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_(
            (char *)cur_game + 0x818, &info);
    }
    break;
}

case 2049:
{
    if (((bool (*)(int))0x9de0ec)((int)vals[0]))
    {
        *(int *)((char *)cur_game + 0x14468) = (int)vals[0];
        Window_change_info info = {0xe, -1};
        _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_(
            (char *)cur_game + 0x818, &info);
    }
    break;
}

case 2050:
{
    if (check_party_no((int)vals[0]))
    {
        *(int *)((char *)cur_game + 0x14478) = (int)vals[0];
        Window_change_info info = {8, -1};
        _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_(
            (char *)cur_game + 0x818, &info);
    }
    break;
}

case 2204:
    if (check_party_no((int)vals[1]))
        set_param(local_variables, (long long)cur_game->parties[(unsigned int)vals[1]].f214);
    break;

case 2290:
    if (check_party_no((int)vals[1]))
        set_param(local_variables, (long long)cur_game->parties[(unsigned int)vals[1]].f2c4);
    break;

case 2291: // get_party_ai_object
    if (check_party_no((int)vals[1]))
        set_param(local_variables,
                  (long long)*(const int *)((char *)&cur_game->parties[(unsigned int)vals[1]] + 0x2c8));
    break;

case 2293: // get_party_ai_current_behavior
    if (check_party_no((int)vals[1]))
        set_param(local_variables,
                  (long long)*(const int *)((char *)&cur_game->parties[(unsigned int)vals[1]] + 0x300));
    break;

case 2173: // store_troop_faction
    if (((bool (*)(int))0x9de0ec)((int)vals[1]))
        set_param(local_variables, (long long)cur_game->troop_kinds[vals[1]].f_284);
    break;

case 2051: // change_screen_equip_other
{
    if (((bool (*)(int))0x9de0ec)((int)vals[0]))
    {
        *(int *)((char *)cur_game + 0x14468) = (int)vals[0];
        Window_change_info info = {3, -1};
        _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_(
            (char *)cur_game + 0x818, &info);
    }
    break;
}

case 2263: // store_quest_troop
    if (((bool (*)(int))0x9ddf1b)((int)vals[1]))
        set_param(local_variables,
                  (long long)*(const int *)((const char *)cur_game->quests + vals[1] * 0xda0 + 0xd68));
    break;

case 2055: // change_screen_quit
{
    Game_window **window = game_screen.m_windows;
    Game_window **end = window + 0x100 / sizeof(Game_window *);
    do
    {
        Game_window *w = *window;
        *(int *)((char *)w + 8) = 0;
        *(int *)((char *)w + 0xc) = 99;
        ++window;
    } while (window != end);
    delete cur_game;
    cur_game = 0;
    game_screen.set_active_window(4);
    break;
}

case 2140: // store_asin
    set_param(local_variables,
              (long long)(asinf((float)vals[1] / (float)basic_game.fixed_point_multiplier) *
                          *(const float *)0x143c788 * (float)basic_game.fixed_point_multiplier));
    break;

case 2141: // store_acos
    set_param(local_variables,
              (long long)(acosf((float)vals[1] / (float)basic_game.fixed_point_multiplier) *
                          *(const float *)0x143c788 * (float)basic_game.fixed_point_multiplier));
    break;

case 2142: // store_atan
{
    float m = (float)basic_game.fixed_point_multiplier;
    set_param(local_variables,
              (long long)(atanf((float)vals[1] / m) * *(const float *)0x143c788 * m));
    break;
}

case 2003: // mission_set_time_speed
    if (!basic_game.mode && cur_mission && vals[0] > 0)
    {
        *(int *)((char *)cur_mission + 0xdbc8) = 0;
        *(float *)((char *)cur_mission + 0xdbb0) =
            (float)vals[0] / (float)basic_game.fixed_point_multiplier;
    }
    break;

case 2077:
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        *(bool *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x9069) = vals[1] != 0;
    break;
}

case 2083:
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        *(bool *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0xb40) = vals[1] != 0;
    break;
}

case 2383: // store_defender_count
{
    if (cur_mission->field_cc70 == 1)
        set_param(local_variables, (long long)cur_mission->compute_normalized_count(1));
    else if (cur_mission->field_cc70 == 0)
        set_param(local_variables, (long long)cur_mission->compute_normalized_count(0));
    else if (*(const int *)0x40f5998 == 0)
        set_param(local_variables, (long long)cur_mission->compute_normalized_count(1));
    else
        set_param(local_variables, (long long)cur_mission->compute_normalized_count(0));
    break;
}

case 2384: // store_attacker_count
{
    if (cur_mission->field_cc70 == 1)
        set_param(local_variables, (long long)cur_mission->compute_normalized_count(0));
    else if (cur_mission->field_cc70 == 0)
        set_param(local_variables, (long long)cur_mission->compute_normalized_count(1));
    else if (*(const int *)0x40f5998 == 0)
        set_param(local_variables, (long long)cur_mission->compute_normalized_count(0));
    else
        set_param(local_variables, (long long)cur_mission->compute_normalized_count(1));
    break;
}

case 2135: // store_random
{
    int n = (int)vals[1];
    int r = 0;
    if (n > 1)
    {
        vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
        r = (int)((vc_rand_seed >> 0x10) & 0x7fff) % n;
    }
    set_param(local_variables, (long long)r);
    break;
}

case 2056: // change_screen_give_members
{
    if (check_party_no((int)vals[0]))
    {
        *(int *)((char *)cur_game + 0x14478) = *(int *)((char *)cur_game + 0x141b8);
        if (vals[0] > 0)
            *(int *)((char *)cur_game + 0x14478) = (int)vals[0];
        Window_change_info info = {7, -1};
        _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_((char *)cur_game + 0x818,
                                                                              &info);
    }
    break;
}

case 2031: // set_background_mesh
{
    if (((bool (*)(int))0x9dddce)((int)vals[0]))
    {
        int menu_no = *(const int *)((char *)cur_game + 0x14464);
        if (((bool (*)(int))0x9dde3d)(menu_no))
            *(rglString *)((char *)cur_game + 0x197f8) = game_mesh_manager.mesh_entries[vals[0]].name;
    }
    break;
}

case 2172: // store_attribute_level
{
    if (((bool (*)(int))0x9de0ec)((int)vals[1]) && (unsigned long long)vals[2] <= 3)
        set_param(local_variables,
                  (long long)*(const int *)((const char *)&cur_game->troop_kinds[vals[1]].strength +
                                            vals[2] * 4));
    break;
}

case 2176: // store troop proficiency
    if (((bool (*)(int))0x9de0ec)((int)vals[1]) && (unsigned long long)vals[2] <= 6)
        set_param(local_variables, (long long)(int)cur_game->troop_kinds[vals[1]].f2b8[(int)vals[2]]);
    break;

case 2326: // str_store_item_name_plural
    if (check_register_no((int)vals[0]) && ((bool (*)(int))0x9de007)((int)vals[1]))
        basic_game.m_2cc0[vals[0]] = *item_kinds[vals[1]].get_plural_name();
    break;

case 2009: // mission_cam_animate_to_screen_color
    if (cur_mission)
    {
        cur_mission->cam_color_source = cur_mission->get_mission_cam_color();
        cur_mission->cam_color_target = (unsigned int)vals[0];
        cur_mission->cam_color_start_msec = rgl_cur_msec[cur_mission->cam_color_timer_type];
        cur_mission->cam_color_duration = (float)vals[1] * 0.001f;
    }
    break;

case 2060: // change_screen_return_to menu
    if (((bool (*)(int))0x9dde3d)((int)vals[0]))
    {
        int menu_no = (int)vals[0];
        *(int *)((char *)cur_game + 0x14464) = menu_no;
        *(int *)0x40f5b24 = menu_no;
        *(int *)0x40f3ec0 = menu_no;
        Window_change_info info = {0x12, -1};
        _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_((char *)cur_game + 0x818, &info);
    }
    break;

case 2136: // store_random_in_range
{
    int n = (int)vals[2] - (int)vals[1];
    int r = 0;
    if (n > 1)
    {
        vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
        r = (int)((vc_rand_seed >> 0x10) & 0x7fff) % n;
    }
    set_param(local_variables, (long long)r + vals[1]);
    break;
}

case 2156: // store party size (sum of stack counts)
{
    Party &party = cur_game->parties[(unsigned int)vals[1]];
    int total = 0;
    for (int i = 0; i < party.num_stacks; i++)
        total += party.stacks[i].cur;
    set_param(local_variables, (long long)total);
    break;
}

case 2355: // str_encode_url
    if (check_register_no((int)vals[0]))
    {
        bool keep_query = false;
        basic_game.m_2cc0[vals[0]] = basic_game.m_2cc0[vals[0]].get_url_encoded(keep_query);
    }
    break;

case 2271: // store current hour of day
    set_param(local_variables,
              (long long)((int)((float)(long)(rgl_cur_msec[cur_game->field_14488] - cur_game->field_14490) /
                                100000.0f) %
                          24));
    break;

case 2080: // store agent field_b4c
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].field_b4c);
    break;
}

case 2081: // store agent follow target
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].follow_agent_no);
    break;
}

case 2082: // store agent field_ad0
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].field_ad0);
    break;
}

case 2097: // agent uses alternate crossbow stance?
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables,
                  (long long)cur_mission->agents[(unsigned int)vals[1]].alt_crossbow_stance);
    break;
}

case 2322: // str_store_troop_name
    if (check_register_no((int)vals[0]) && ((bool (*)(int))0x9de0ec)((int)vals[1]))
    {
        // Troop layout: bool use_stored_name @0x0, rglString name @0x8, rglString id @0x1d0.
        const char *troop = (const char *)&cur_game->troop_kinds[(int)vals[1]];
        const rglString *name = (const rglString *)(troop + 0x8);
        if (!*(const bool *)troop)
        {
            const rglString *translated = language_manager.get_data_text(*(const rglString *)(troop + 0x1d0));
            if (translated)
                name = translated;
        }
        basic_game.m_2cc0[(int)vals[0]] = *name;
    }
    break;

case 2335: // str_store_faction_name
    if (check_register_no((int)vals[0]) && ((bool (*)(int))0x9de076)((int)vals[1]))
    {
        // Faction layout: rglString name @0x0, bool use_stored_name @0x98, rglString id @0xa0.
        const char *faction = cur_game->field_141f8 + vals[1] * 0xd48;
        const rglString *name = (const rglString *)faction;
        if (!*(const bool *)(faction + 0x98))
        {
            const rglString *translated = language_manager.get_data_text(*(const rglString *)(faction + 0xa0));
            if (translated)
                name = translated;
        }
        basic_game.m_2cc0[vals[0]] = *name;
    }
    break;

case 2323: // str_store_troop_name_plural
    if (check_register_no((int)vals[0]) && ((bool (*)(int))0x9de0ec)((int)vals[1]))
        basic_game.m_2cc0[vals[0]] = *((const Troop *)&cur_game->troop_kinds[vals[1]])->get_plural_name();
    break;

case 2324: // str_store_troop_name_by_count
    if (check_register_no((int)vals[0]) && ((bool (*)(int))0x9de0ec)((int)vals[1]))
    {
        if (vals[2] > 1)
            basic_game.m_2cc0[vals[0]] = *((const Troop *)&cur_game->troop_kinds[vals[1]])->get_plural_name();
        else
        {
            const char *troop = (const char *)&cur_game->troop_kinds[vals[1]];
            const rglString *name = (const rglString *)(troop + 0x8);
            if (!*(const bool *)troop)
            {
                const rglString *translated = language_manager.get_data_text(*(const rglString *)(troop + 0x1d0));
                if (translated)
                    name = translated;
            }
            basic_game.m_2cc0[vals[0]] = *name;
        }
    }
    break;

case 2325: // str_store_item_name
    if (check_register_no((int)vals[0]) && ((bool (*)(int))0x9de007)((int)vals[1]))
    {
        Item_kind &kind = item_kinds[vals[1]];
        const rglString *name = language_manager.get_data_text(kind.name);
        if (!name)
            name = &kind.untranslated_name;
        basic_game.m_2cc0[vals[0]] = *name;
    }
    break;

case 2330: // str_store_party_name
    if (check_register_no((int)vals[0]) && check_party_no((int)vals[1]))
    {
        Party &party = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]);
        const rglString *name = &party.str_b0;
        if (!*(bool *)0x448f9cc)
            name = ((const rglString *(*)(Party *))0x9de7f2)(&party); // translated party name
        basic_game.m_2cc0[vals[0]] = *name;
    }
    break;

case 2346: // str_store_party_group_name
    if (check_register_no((int)vals[0]) && (unsigned long long)vals[1] <= 8)
    {
        char buf[1024];
        rgl_snprintf(buf, sizeof buf, cur_game->party_groups[vals[1]].char_p());
        basic_game.m_2cc0[vals[0]] = buf;
    }
    break;

case 2327: // str_store_item_name_by_count
    if (check_register_no((int)vals[0]) && ((bool (*)(int))0x9de007)((int)vals[1]))
    {
        if (vals[2] > 1)
            basic_game.m_2cc0[vals[0]] = *item_kinds[vals[1]].get_plural_name();
        else
        {
            Item_kind &kind = item_kinds[vals[1]];
            const rglString *name = language_manager.get_data_text(kind.name);
            if (!name)
                name = &kind.untranslated_name;
            basic_game.m_2cc0[vals[0]] = *name;
        }
    }
    break;

case 2350: // str_store_player_username
    if (check_register_no((int)vals[0]))
    {
        int player_no = (int)vals[1];
        if (((bool (*)(int *))0x9de378)(&player_no))
            basic_game.m_2cc0[vals[0]] = multiplayer_data.players[vals[1]].string_f1b8;
    }
    break;

case 2143: // store atan2 (fixed point, degrees)
{
    float fpm = (float)basic_game.fixed_point_multiplier;
    float y = (float)vals[1] / fpm;
    float x = (float)vals[2] / fpm;
    set_param(local_variables,
              (long long)(atan2f(y, x) * 57.2957763671875f * (float)basic_game.fixed_point_multiplier));
    break;
}

case 2096: // set agent input flag
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
    {
        Agent_input_subobj *input = cur_mission->agents[(unsigned int)vals[0]].input;
        if (input)
            input->field_170 = vals[1] != 0;
    }
    break;
}

case 2240: // store active quest of conversation partner
{
    int found = -1;
    int num_quests = *(int *)((char *)cur_game + 0x14220);
    for (int i = 0; i < num_quests; i++)
    {
        Quest &quest = cur_game->quests[i];
        if ((quest.m_398 & 0x100) && (quest.m_2f8 & 2) && quest.m_d74 == conversation_man.non_utterer_id)
            found = i;
    }
    set_param(local_variables, (long long)found);
    break;
}

case 2388: // setup troop overlay at position register
    if (((bool (*)(int))0x9de0ec)((int)vals[0]) && check_register_no((int)vals[1]) && vals[2] >= 0)
        cur_game->setup_slot_troop_overlay(*(const Troop *)&cur_game->troop_kinds[vals[0]],
                                           *(const rglVec2 *)&basic_game.position_registers[vals[1]].o,
                                           (int)vals[2]);
    break;

case 2157: // store party size of leading regular stacks
{
    Party &party = cur_game->parties[(unsigned int)vals[1]];
    int total = 0;
    for (int i = 0; i < party.num_stacks; i++)
    {
        if (party.stacks[i].flags & 1)
            break;
        total += party.stacks[i].cur;
    }
    set_param(local_variables, (long long)total);
    break;
}
