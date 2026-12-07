// Operation::run opcodes 500..699 (slots).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_slots.inc

case 604: // set sound manager field at +0x13dc
    *(int *)((char *)&rgl_sound_manager + 0x13dc) = (int)vals[0];
    break;

case 603: // set sound mood
    rgl_sound_manager.set_mood((int)vals[0]);
    break;

case 609: // stop all sounds
    rgl_sound_manager.stop_all_sounds(vals[0] != 0);
    break;

case 616: // stop sound
    if (vals[0] >= 0)
        rgl_sound_manager.stop_sound((int)vals[0]);
    break;

case 615: // store game field at 0x19bc0
    set_param(local_variables, (long long)*(const int *)((const char *)cur_game + 0x19bc0));
    break;

case 602: // set current track
{
    int track_id = (int)vals[0];
    const long long *begin = *(const long long *const *)((const char *)&rgl_sound_manager + 0x38);
    const long long *end = *(const long long *const *)((const char *)&rgl_sound_manager + 0x40);
    if (track_id >= 0 && track_id < (int)(end - begin))
        *(int *)((char *)&rgl_sound_manager + 0x74) = track_id;
    else if (rgl_config.m_at_0xe4 == 0 && rgl_config.m_at_0xe8 == 0)
    {
        char buf[0x200];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Track ID: %d", current_opcode,
                     track_id);
        report_script_error(buf);
    }
    break;
}

case 601: // play track (queue next track and options)
{
    int track_id = (int)vals[0];
    const long long *begin = *(const long long *const *)((const char *)&rgl_sound_manager + 0x38);
    const long long *end = *(const long long *const *)((const char *)&rgl_sound_manager + 0x40);
    bool valid = track_id >= 0 && track_id < (int)(end - begin);
    if (!valid && rgl_config.m_at_0xe4 == 0 && rgl_config.m_at_0xe8 == 0)
    {
        char buf[0x200];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Track ID: %d", current_opcode,
                     track_id);
        report_script_error(buf);
    }
    if (valid && (unsigned long long)vals[1] <= 2)
    {
        *(int *)((char *)&rgl_sound_manager + 0x70) = (int)vals[1];
        *(int *)((char *)&rgl_sound_manager + 0x6c) = (int)vals[0];
    }
    break;
}

case 564: // party template slot ge
{
    extern char *party_templates;
    int template_no = (int)vals[0];
    res = false;
    if (template_no >= 0 && template_no < *(const int *)0x2101680)
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *tmpl = (const char *)party_templates + vals[0] * 0x1c8;
            const long long *begin = *(const long long *const *)(tmpl + 0x1b0);
            const long long *end = *(const long long *const *)(tmpl + 0x1b8);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value >= vals[2];
        }
    }
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Party Template ID: %d",
                     current_opcode, template_no);
        report_script_error(buf);
    }
    break;
}

case 567: // item kind slot ge
{
    int item_no = (int)vals[0];
    res = false;
    if (item_no >= 0 && item_no < num_item_kinds)
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *kind = (const char *)item_kinds + vals[0] * 0xd28;
            const long long *begin = *(const long long *const *)(kind + 0x210);
            const long long *end = *(const long long *const *)(kind + 0x218);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value >= vals[2];
        }
    }
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 540: // troop slot eq
{
    int troop_no = (int)vals[0];
    res = false;
    if (troop_no >= 0 && troop_no < *(const int *)((const char *)cur_game + 0x141b0))
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *kind = (const char *)cur_game->troop_kinds + vals[0] * 0x1070;
            const long long *begin = *(const long long *const *)(kind + 0x1058);
            const long long *end = *(const long long *const *)(kind + 0x1060);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value == vals[2];
        }
    }
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
    }
    break;
}

case 544: // party template slot eq
{
    extern char *party_templates;
    int template_no = (int)vals[0];
    res = false;
    if (template_no >= 0 && template_no < *(const int *)0x2101680)
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *tmpl = (const char *)party_templates + vals[0] * 0x1c8;
            const long long *begin = *(const long long *const *)(tmpl + 0x1b0);
            const long long *end = *(const long long *const *)(tmpl + 0x1b8);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value == vals[2];
        }
    }
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Party Template ID: %d",
                     current_opcode, template_no);
        report_script_error(buf);
    }
    break;
}

case 547: // item kind slot eq
{
    int item_no = (int)vals[0];
    res = false;
    if (item_no >= 0 && item_no < num_item_kinds)
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *kind = (const char *)item_kinds + vals[0] * 0xd28;
            const long long *begin = *(const long long *const *)(kind + 0x210);
            const long long *end = *(const long long *const *)(kind + 0x218);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value == vals[2];
        }
    }
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 541: // party slot eq
{
    int party_no = (int)vals[0];
    res = false;
    if (check_party_no(party_no))
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            Party &party = cur_game->parties[(unsigned int)vals[0]];
            const long long *begin = *(const long long *const *)((const char *)&party + 0x53d8);
            const long long *end = *(const long long *const *)((const char *)&party + 0x53e0);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value == vals[2];
        }
    }
    break;
}

case 542: // faction slot eq
{
    int faction_no = (int)vals[0];
    res = false;
    if (((bool (*)(int))0x9de076)(faction_no))
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *faction = cur_game->field_141f8 + vals[0] * 0xd48;
            const long long *begin = *(const long long *const *)(faction + 0x368);
            const long long *end = *(const long long *const *)(faction + 0x370);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value == vals[2];
        }
    }
    break;
}

case 546: // quest slot eq
{
    int quest_no = (int)vals[0];
    res = false;
    if (((bool (*)(int))0x9ddf1b)(quest_no))
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *quest = (const char *)cur_game->quests + vals[0] * 0xda0;
            const long long *begin = *(const long long *const *)(quest + 0xd88);
            const long long *end = *(const long long *const *)(quest + 0xd90);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value == vals[2];
        }
    }
    break;
}

case 545: // agent slot eq
{
    res = false;
    int obj_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&obj_no))
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *obj = (const char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x108;
            const long long *begin = *(const long long *const *)obj;
            const long long *end = *(const long long *const *)(obj + 8);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value == vals[2];
        }
    }
    break;
}

case 550: // scene prop slot eq
{
    res = false;
    int obj_no = (int)vals[0];
    if (((bool (*)(int *))0x9de64d)(&obj_no))
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *obj = (const char *)&cur_mission->mission_objects[(unsigned int)vals[0]] + 0x298;
            const long long *begin = *(const long long *const *)obj;
            const long long *end = *(const long long *const *)(obj + 8);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value == vals[2];
        }
    }
    break;
}

case 565: // agent slot ge
{
    res = false;
    int obj_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&obj_no))
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *obj = (const char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x108;
            const long long *begin = *(const long long *const *)obj;
            const long long *end = *(const long long *const *)(obj + 8);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value >= vals[2];
        }
    }
    break;
}

case 548: // player slot eq
{
    int player_no = (int)vals[0];
    res = false;
    if (((bool (*)(const int *))0x9de378)(&player_no))
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *player = (const char *)(vals[0] * 0x103c8 + 0x3127360);
            const long long *begin = *(const long long *const *)(player + 0x8);
            const long long *end = *(const long long *const *)(player + 0x10);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value == vals[2];
        }
    }
    break;
}

case 520: // troop get slot
{
    long long value = 0;
    if (((bool (*)(int))0x9de0ec)((int)vals[1]))
    {
        unsigned long long slot = (unsigned long long)vals[2];
        if (slot <= 0xfffff)
        {
            const char *obj = (const char *)cur_game->troop_kinds + vals[1] * 0x1070;
            const long long *begin = *(const long long *const *)(obj + 0x1058);
            const long long *end = *(const long long *const *)(obj + 0x1058 + 8);
            int index = (int)vals[2];
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
        }
    }
    set_param(local_variables, value);
    break;
}

case 521: // party get slot
{
    long long value = 0;
    if (check_party_no((int)vals[1]))
    {
        unsigned long long slot = (unsigned long long)vals[2];
        if (slot <= 0xfffff)
        {
            const char *obj = (const char *)&cur_game->parties[(unsigned int)vals[1]];
            const long long *begin = *(const long long *const *)(obj + 0x53d8);
            const long long *end = *(const long long *const *)(obj + 0x53d8 + 8);
            int index = (int)vals[2];
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
        }
    }
    set_param(local_variables, value);
    break;
}

case 522: // faction get slot
{
    long long value = 0;
    if (((bool (*)(int))0x9de076)((int)vals[1]))
    {
        unsigned long long slot = (unsigned long long)vals[2];
        if (slot <= 0xfffff)
        {
            const char *obj = cur_game->field_141f8 + vals[1] * 0xd48;
            const long long *begin = *(const long long *const *)(obj + 0x368);
            const long long *end = *(const long long *const *)(obj + 0x368 + 8);
            int index = (int)vals[2];
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
        }
    }
    set_param(local_variables, value);
    break;
}

case 523: // scene get slot
{
    long long value = 0;
    if (((bool (*)(int))0x9ddb9c)((int)vals[1]))
    {
        unsigned long long slot = (unsigned long long)vals[2];
        if (slot <= 0xfffff)
        {
            const char *obj = (const char *)cur_game->sites + vals[1] * 0x8328;
            const long long *begin = *(const long long *const *)(obj + 0x8278);
            const long long *end = *(const long long *const *)(obj + 0x8278 + 8);
            int index = (int)vals[2];
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
        }
    }
    set_param(local_variables, value);
    break;
}

case 524: // party template get slot
{
    extern char *party_templates;
    long long value = 0;
    if (((bool (*)(int))0x9ddeac)((int)vals[1]))
    {
        unsigned long long slot = (unsigned long long)vals[2];
        if (slot <= 0xfffff)
        {
            const char *obj = (const char *)party_templates + vals[1] * 0x1c8;
            const long long *begin = *(const long long *const *)(obj + 0x1b0);
            const long long *end = *(const long long *const *)(obj + 0x1b0 + 8);
            int index = (int)vals[2];
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
        }
    }
    set_param(local_variables, value);
    break;
}

case 526: // quest get slot
{
    long long value = 0;
    if (((bool (*)(int))0x9ddf1b)((int)vals[1]))
    {
        unsigned long long slot = (unsigned long long)vals[2];
        if (slot <= 0xfffff)
        {
            const char *obj = (const char *)cur_game->quests + vals[1] * 0xda0;
            const long long *begin = *(const long long *const *)(obj + 0xd88);
            const long long *end = *(const long long *const *)(obj + 0xd88 + 8);
            int index = (int)vals[2];
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
        }
    }
    set_param(local_variables, value);
    break;
}

case 527: // item kind get slot
{
    long long value = 0;
    if (((bool (*)(int))0x9de007)((int)vals[1]))
    {
        unsigned long long slot = (unsigned long long)vals[2];
        if (slot <= 0xfffff)
        {
            const char *obj = (const char *)item_kinds + vals[1] * 0xd28;
            const long long *begin = *(const long long *const *)(obj + 0x210);
            const long long *end = *(const long long *const *)(obj + 0x210 + 8);
            int index = (int)vals[2];
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
        }
    }
    set_param(local_variables, value);
    break;
}

case 528: // player get slot
{
    int player_no = (int)vals[1];
    long long value = 0;
    if (((bool (*)(const int *))0x9de378)(&player_no))
    {
        unsigned long long slot = (unsigned long long)vals[2];
        if (slot <= 0xfffff)
        {
            const char *obj = (const char *)(vals[1] * 0x103c8 + 0x3127360);
            const long long *begin = *(const long long *const *)(obj + 0x8);
            const long long *end = *(const long long *const *)(obj + 0x8 + 8);
            int index = (int)vals[2];
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
        }
    }
    set_param(local_variables, value);
    break;
}

case 500: // troop set slot
    if (((bool (*)(int))0x9de0ec)((int)vals[0]))
    {
        long long slot = vals[1];
        if ((unsigned long long)slot <= 0xfffff)
        {
            Custom_data *slots = (Custom_data *)((char *)cur_game->troop_kinds + vals[0] * 0x1070 + 0x1058);
            int size = (int)slot + 1;
            _ZN11Custom_data11ensure_sizeERKi(slots, size);
            slots->data[slot] = vals[2];
        }
    }
    break;

case 501: // party set slot
    if (check_party_no((int)vals[0]))
    {
        long long slot = vals[1];
        if ((unsigned long long)slot <= 0xfffff)
        {
            Custom_data *slots = (Custom_data *)((char *)&_ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]) + 0x53d8);
            int size = (int)slot + 1;
            _ZN11Custom_data11ensure_sizeERKi(slots, size);
            slots->data[slot] = vals[2];
        }
    }
    break;

case 502: // faction set slot
    if (((bool (*)(int))0x9de076)((int)vals[0]))
    {
        long long slot = vals[1];
        if ((unsigned long long)slot <= 0xfffff)
        {
            Custom_data *slots = (Custom_data *)(cur_game->field_141f8 + vals[0] * 0xd48 + 0x368);
            int size = (int)slot + 1;
            _ZN11Custom_data11ensure_sizeERKi(slots, size);
            slots->data[slot] = vals[2];
        }
    }
    break;

case 503: // scene set slot
    if (((bool (*)(int))0x9ddb9c)((int)vals[0]))
    {
        long long slot = vals[1];
        if ((unsigned long long)slot <= 0xfffff)
        {
            Custom_data *slots = (Custom_data *)((char *)cur_game->sites + vals[0] * 0x8328 + 0x8278);
            int size = (int)slot + 1;
            _ZN11Custom_data11ensure_sizeERKi(slots, size);
            slots->data[slot] = vals[2];
        }
    }
    break;

case 504: // party template set slot
    if (((bool (*)(int))0x9ddeac)((int)vals[0]))
    {
        long long slot = vals[1];
        if ((unsigned long long)slot <= 0xfffff)
        {
            extern char *party_templates;
            Custom_data *slots = (Custom_data *)(party_templates + vals[0] * 0x1c8 + 0x1b0);
            int size = (int)slot + 1;
            _ZN11Custom_data11ensure_sizeERKi(slots, size);
            slots->data[slot] = vals[2];
        }
    }
    break;

case 506: // quest set slot
    if (((bool (*)(int))0x9ddf1b)((int)vals[0]))
    {
        long long slot = vals[1];
        if ((unsigned long long)slot <= 0xfffff)
        {
            Custom_data *slots = (Custom_data *)((char *)cur_game->quests + vals[0] * 0xda0 + 0xd88);
            int size = (int)slot + 1;
            _ZN11Custom_data11ensure_sizeERKi(slots, size);
            slots->data[slot] = vals[2];
        }
    }
    break;

case 507: // item kind set slot
    if (((bool (*)(int))0x9de007)((int)vals[0]))
    {
        long long slot = vals[1];
        if ((unsigned long long)slot <= 0xfffff)
        {
            Custom_data *slots = (Custom_data *)((char *)item_kinds + vals[0] * 0xd28 + 0x210);
            int size = (int)slot + 1;
            _ZN11Custom_data11ensure_sizeERKi(slots, size);
            slots->data[slot] = vals[2];
        }
    }
    break;

case 508: // player set slot
{
    int player_no = (int)vals[0];
    if (((bool (*)(int *))0x9de378)(&player_no))
    {
        long long slot = vals[1];
        if ((unsigned long long)slot <= 0xfffff)
        {
            Custom_data *slots = (Custom_data *)((char *)&multiplayer_data.players[vals[0]] + 0xf3f0);
            int size = (int)slot + 1;
            _ZN11Custom_data11ensure_sizeERKi(slots, size);
            slots->data[slot] = vals[2];
        }
    }
    break;
}

case 509: // team set slot
    if ((unsigned long long)vals[0] <= 7)
    {
        long long slot = vals[1];
        if ((unsigned long long)slot <= 0xfffff)
        {
            Custom_data *slots = (Custom_data *)((char *)cur_mission + vals[0] * 0x40 + 0xc660 + 0x10);
            int size = (int)slot + 1;
            _ZN11Custom_data11ensure_sizeERKi(slots, size);
            slots->data[slot] = vals[2];
        }
    }
    break;

case 529: // team get slot
{
    long long value = 0;
    if ((unsigned long long)vals[1] <= 7)
    {
        unsigned long long slot = (unsigned long long)vals[2];
        if (slot <= 0xfffff)
        {
            const char *team = (const char *)cur_mission + vals[1] * 0x40 + 0xc660;
            const long long *begin = *(const long long *const *)(team + 0x10);
            const long long *end = *(const long long *const *)(team + 0x18);
            if (slot < (unsigned long long)(end - begin))
                value = begin[slot];
        }
    }
    set_param(local_variables, value);
    break;
}

case 549: // team slot eq
{
    res = false;
    if ((unsigned long long)vals[0] <= 7)
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *team = (const char *)cur_mission + vals[0] * 0x40 + 0xc660;
            const long long *begin = *(const long long *const *)(team + 0x10);
            const long long *end = *(const long long *const *)(team + 0x18);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value == vals[2];
        }
    }
    break;
}

case 569: // team slot ge
{
    res = false;
    if ((unsigned long long)vals[0] <= 7)
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *team = (const char *)cur_mission + vals[0] * 0x40 + 0xc660;
            const long long *begin = *(const long long *const *)(team + 0x10);
            const long long *end = *(const long long *const *)(team + 0x18);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value >= vals[2];
        }
    }
    break;
}

case 560: // troop slot ge
{
    int troop_no = (int)vals[0];
    res = false;
    if (((bool (*)(int))0x9de0ec)(troop_no))
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *kind = (const char *)cur_game->troop_kinds + vals[0] * 0x1070;
            const long long *begin = *(const long long *const *)(kind + 0x1058);
            const long long *end = *(const long long *const *)(kind + 0x1060);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value >= vals[2];
        }
    }
    break;
}

case 561: // party slot ge
{
    int party_no = (int)vals[0];
    res = false;
    if (check_party_no(party_no))
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            Party &party = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]);
            const long long *begin = *(const long long *const *)((const char *)&party + 0x53d8);
            const long long *end = *(const long long *const *)((const char *)&party + 0x53e0);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value >= vals[2];
        }
    }
    break;
}

case 562: // faction slot ge
{
    int faction_no = (int)vals[0];
    res = false;
    if (((bool (*)(int))0x9de076)(faction_no))
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *faction = (const char *)cur_game->field_141f8 + vals[0] * 0xd48;
            const long long *begin = *(const long long *const *)(faction + 0x368);
            const long long *end = *(const long long *const *)(faction + 0x370);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value >= vals[2];
        }
    }
    break;
}

case 563: // scene slot ge
{
    int scene_no = (int)vals[0];
    res = false;
    if (((bool (*)(int))0x9ddb9c)(scene_no))
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *site = (const char *)cur_game->sites + vals[0] * 0x8328;
            const long long *begin = *(const long long *const *)(site + 0x8278);
            const long long *end = *(const long long *const *)(site + 0x8280);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value >= vals[2];
        }
    }
    break;
}

case 566: // quest slot ge
{
    int quest_no = (int)vals[0];
    res = false;
    if (((bool (*)(int))0x9ddf1b)(quest_no))
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *quest = (const char *)cur_game->quests + vals[0] * 0xda0;
            const long long *begin = *(const long long *const *)(quest + 0xd88);
            const long long *end = *(const long long *const *)(quest + 0xd90);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value >= vals[2];
        }
    }
    break;
}

case 568: // player slot ge
{
    int player_no = (int)vals[0];
    res = false;
    if (((bool (*)(const int *))0x9de378)(&player_no))
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *player = (const char *)(vals[0] * 0x103c8 + 0x3127360);
            const long long *begin = *(const long long *const *)(player + 0x8);
            const long long *end = *(const long long *const *)(player + 0x10);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value >= vals[2];
        }
    }
    break;
}

case 543: // scene slot eq
{
    int scene_no = (int)vals[0];
    res = false;
    if (((bool (*)(int))0x9ddb9c)(scene_no))
    {
        unsigned long long slot = (unsigned long long)vals[1];
        if (slot <= 0xfffff)
        {
            const char *site = (const char *)cur_game->sites + vals[0] * 0x8328;
            const long long *begin = *(const long long *const *)(site + 0x8278);
            const long long *end = *(const long long *const *)(site + 0x8280);
            int index = (int)vals[1];
            long long value = 0;
            if ((unsigned long long)(long long)index < (unsigned long long)(end - begin))
                value = begin[index];
            res = value == vals[2];
        }
    }
    break;
}
