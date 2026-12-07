// Operation::run opcodes 2400..2767 (misc & Warband extensions).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_misc.inc

case 2723: // item has property bits
{
    int item_no = (int)vals[0];
    if (item_no >= 0 && item_no < num_item_kinds)
        res = (item_kinds[vals[0]].properties & (unsigned long long)vals[1]) != 0;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2724: // item has capability bits
{
    int item_no = (int)vals[0];
    if (item_no >= 0 && item_no < num_item_kinds)
        res = (item_kinds[vals[0]].capabilities & (unsigned long long)vals[1]) != 0;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2725: // item has flag bit
{
    int item_no = (int)vals[0];
    if (item_no >= 0 && item_no < num_item_kinds)
        res = (item_kinds[vals[0]].field_cc8 & (long long)(int)_rgl_two_to_the_power_table[(int)vals[1]]) != 0;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2716: // item head armor
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].head_armor_val);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2701: // item value
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].value);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2702: // item difficulty
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].difficulty);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2703: // item head armor
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].head_armor_val);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2704: // item body armor
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].body_armor_val);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2705: // item accuracy
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].accuracy_val);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2706: // item hit points
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].hit_points);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2707: // item missile speed
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].missile_len);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2708: // item speed rating
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].speed_rating);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2709: // item horse speed
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].horse_speed);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2710: // item max ammo
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].max_ammo);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2711: // item accuracy
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].accuracy_val);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2713: // store item missile length (fixed point)
    if (((bool (*)(int))0x9de007)((int)vals[1]))
    {
        float length = 1.0f;
        int missile_len = item_kinds[vals[1]].missile_len;
        if (missile_len)
            length = (float)missile_len * 0.01f;
        set_param(local_variables, (long long)(length * (float)basic_game.fixed_point_multiplier));
    }
    break;

case 2726: // item has faction
    if (((bool (*)(int))0x9de007)((int)vals[0]) && ((bool (*)(int))0x9de076)((int)vals[1]))
    {
        const Item_kind &kind = item_kinds[vals[0]];
        int n = kind.num_factions;
        if (n != 0)
        {
            int faction_no = (int)vals[1];
            res = false;
            for (int i = 0; i < n; i++)
                if (kind.factions[i] == faction_no)
                {
                    res = true;
                    break;
                }
        }
    }
    break;

case 2750: // str_store troop face keys
    if (check_register_no((int)vals[0]) && ((bool (*)(int))0x9de0ec)((int)vals[1]))
    {
        const Troop_kind &troop = cur_game->troop_kinds[vals[1]];
        const unsigned long long *keys = vals[2] != 0 ? troop.face_keys_2 : troop.face_keys;
        basic_game.m_2cc0[vals[0]] = ((rglString(*)(const void *))0x9de21a)(keys);
    }
    break;

case 2747: // str_store player field_f2f0 as string
{
    if (check_register_no((int)vals[0]))
    {
        int player_no = (int)vals[1];
        if (((bool (*)(int *))0x9de378)(&player_no))
            basic_game.m_2cc0[vals[0]] = ((rglString(*)(const void *))0x9de21a)(
                (char *)&multiplayer_data.players[vals[1]] + 0xf2f0);
    }
    break;
}

case 2714: // item horse speed (alt)
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].horse_speed);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2715: // item speed rating
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].speed_rating);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2717: // item field d04
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[1]].field_d04);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2718: // item swing damage
{
    int item_no = (int)vals[0];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)(unsigned char)item_kinds[vals[0]].swing_damage);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2719: // item swing damage type
{
    int item_no = (int)vals[0];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)((item_kinds[vals[0]].swing_damage >> 8) & 3));
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2720: // item thrust damage
{
    int item_no = (int)vals[0];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)(unsigned char)item_kinds[vals[0]].thrust_damage);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2721: // item thrust damage type
{
    int item_no = (int)vals[0];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)((item_kinds[vals[0]].thrust_damage >> 8) & 3));
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2722: // item horse charge
{
    int item_no = (int)vals[0];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)item_kinds[vals[0]].horse_charge);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2700: // item weight
{
    int item_no = (int)vals[0];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)(item_kinds[vals[0]].weight * 100));
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 2670: // store agent AI cache count
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].num_ai_cache);
    break;
}

case 2712: // store item horse speed (fixed point)
    if (((bool (*)(int))0x9de007)((int)vals[1]))
        set_param(local_variables, (long long)((float)basic_game.fixed_point_multiplier *
                                               ((float)item_kinds[vals[1]].horse_speed * 0.01f)));
    break;
