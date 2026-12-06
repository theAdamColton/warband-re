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
