// Operation::run opcodes 1400..1699 (troops & items).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_troop_item.inc

case 1627: // get accessible point near position
    if (check_register_no((int)vals[0]) && check_register_no((int)vals[1]) && vals[2] >= 0)
        _ZN4Game29get_accessible_point_near_posE7rglVec2fRS0_(
            cur_game, *(rglVec2 *)&basic_game.position_registers[vals[1]].o, (float)vals[2],
            *(rglVec2 *)&basic_game.position_registers[vals[0]].o);
    break;

case 1628: // get random point near position (no accessibility requirement)
    res = false;
    if (check_register_no((int)vals[0]) && check_register_no((int)vals[1]) && vals[2] >= 0)
        res = cur_game->get_random_point_near_pos(*(rglVec2 *)&basic_game.position_registers[vals[1]].o,
                                                        (float)vals[2],
                                                        *(rglVec2 *)&basic_game.position_registers[vals[0]].o, false);
    break;

case 1629: // get random point near position
    res = false;
    if (check_register_no((int)vals[0]) && check_register_no((int)vals[1]) && vals[2] >= 0)
        res = cur_game->get_random_point_near_pos(*(rglVec2 *)&basic_game.position_registers[vals[1]].o,
                                                        (float)vals[2],
                                                        *(rglVec2 *)&basic_game.position_registers[vals[0]].o, true);
    break;

case 1630: // count troops (members and prisoners) of a kind in party
    if (check_party_no((int)vals[1]) && ((bool (*)(int))0x9de0ec)((int)vals[2]))
    {
        int members = cur_game->count_troops_in_party((int)vals[2], (int)vals[1], false);
        set_param(local_variables,
                  (long long)(members + cur_game->count_troops_in_party((int)vals[2], (int)vals[1], true)));
    }
    break;

case 1613: // party force add members
    if (check_party_no((int)vals[0]) && ((bool (*)(int))0x9de0ec)((int)vals[1]) && vals[2] > 0)
    {
        int troop_no = (int)vals[1];
        _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0])
            .force_add_member(troop_no, (int)vals[2], 0, 0);
    }
    break;

case 1614: // party force add prisoners
    if (check_party_no((int)vals[0]) && ((bool (*)(int))0x9de0ec)((int)vals[1]) && vals[2] > 0)
    {
        int troop_no = (int)vals[1];
        _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0])
            .force_add_member(troop_no, (int)vals[2], 1, 0);
    }
    break;

case 1676: // party set icon
    if (check_party_no((int)vals[0]) && ((bool (*)(int))0x9ddcf0)((int)vals[1]))
    {
        Party &party = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]);
        party.flags = (party.flags & ~0xffULL) | (unsigned char)vals[1];
        _ZN5Party16setup_party_iconEv(&_ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]));
    }
    break;

case 1677: // party set banner icon
    if (check_party_no((int)vals[0]) && ((bool (*)(int))0x9ddcf0)((int)vals[1]))
    {
        _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).f23c = (int)vals[1];
        _ZN5Party16setup_party_iconEv(&_ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]));
    }
    break;

case 1690:
    set_param(local_variables, *(const int *)(cur_meta_mission + 0x1c));
    break;

case 1691:
{
    int value = (int)vals[0];
    if (value > 5)
        value = 5;
    if (value < -32)
        value = -32;
    *(int *)(cur_meta_mission + 0x1c) = value;
    break;
}

case 1661:
    if (check_party_no((int)vals[0]))
        cur_game->detach_party((int)vals[0]);
    break;

case 1663:
    if (check_party_no((int)vals[0]))
        cur_game->quick_attach_party_to_current_battle((int)vals[0], (int)vals[1]);
    break;

case 1695:
{
    int count = 0;
    if (check_party_no((int)vals[1]))
    {
        std::vector<int> &attached = cur_game->parties[(int)vals[1]].attached_parties;
        unsigned long long bytes = reinterpret_cast<char *>(attached.end().base()) -
                                   reinterpret_cast<char *>(attached.begin().base());
        count = (int)(bytes >> 2);
    }
    set_param(local_variables, count);
    break;
}

case 1510:
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        _ZN4Game22ensure_inventory_spaceEii(cur_game, troop_no, (int)vals[1]);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d",
                     current_opcode, troop_no);
        report_script_error(buf);
    }
    break;
}

case 1511: // sort troop inventory
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
    {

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

case 1512: // add merchandise to troop
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
    {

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

case 1528: // add gold to troop
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
    {
        if (vals[1] != 0)
        {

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

case 1603: // set or clear party flags
    if (check_party_no((int)vals[0]))
    {
        if (vals[2] != 0)
            _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).flags |= vals[1];
        else
            _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).flags &= ~vals[1];
        _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).flag_289 = 1;
        _ZN5Party16setup_party_iconEv(&_ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]));
    }
    break;

case 1604: // set party field 0x27c
    if (check_party_no((int)vals[0]))
        cur_game->parties[(int)vals[0]].f27c = vals[1];
    break;

case 1694: // get attached party parent
{
    long long value = -1;
    if (check_party_no((int)vals[1]))
        value = cur_game->parties[(int)vals[1]].f2a8;
    set_param(local_variables, value);
    break;
}

case 1696: // get attached party by index
{
    long long value = -1;
    if (check_party_no((int)vals[1]))
    {
        std::vector<int> &attached = cur_game->parties[(int)vals[1]].attached_parties;
        if ((unsigned long long)vals[2] < attached.size())
            value = cur_game->parties[(int)vals[1]].attached_parties[vals[2]];
    }
    set_param(local_variables, value);
    break;
}

case 1666: // leave battle
    if (check_party_no((int)vals[0]))
        cur_game->parties[(int)vals[0]].leave_battle();
    break;

case 1517: // set troop class
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        cur_game->troop_kinds[vals[0]].troop_class = (int)vals[1];
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
    }
    break;
}

case 1507: // troop is hero
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        res = (cur_game->troop_kinds[vals[0]].flags >> 4) & 1;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
    }
    break;
}

case 1533: // reset troop equipment
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
    {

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

case 1648: // set party field 0x21c
    if (check_party_no((int)vals[0]))
        cur_game->parties[(int)vals[0]].f21c = (int)vals[1];
    break;

case 1674: // add experience to party
    if (check_party_no((int)vals[0]) && vals[1] > 0)
        cur_game->add_experience_to_party((int)vals[0], (float)vals[1]);
    break;

case 1490: // set party field 0x141e4 (scaled, clamped)
{
    float value = (float)vals[0] * 0.01f;
    if (value < 0.0f)
        value = 0.0f;
    else if (value > 1000.0f)
        value = 1000.0f;
    *(float *)((char *)cur_game + 0x141e4) = value;
    break;
}

case 1509: // clear troop flag 0x1000
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
    {
        if (vals[1] != 0)
            cur_game->troop_kinds[troop_no].flags &= 0xffffffffffffefffULL;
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

case 1570: // get item kind type
{
    int item_no = (int)vals[1];
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables, (long long)(item_kinds[item_no].properties & 0xff));
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 1643: // set party field 0x2d4
    if (check_party_no((int)vals[0]))
        cur_game->parties[(int)vals[0]].f2d4 = (float)vals[1];
    break;

case 1645: // set party field 0x220
    if (check_party_no((int)vals[0]))
        *(float *)((char *)&cur_game->parties[(int)vals[0]] + 0x220) = (float)vals[1] / 100.0f;
    break;

case 1675: // add party template to party
{
    int party_no = (int)vals[0];
    int template_no = (int)vals[1];
    if (check_party_no(party_no))
    {
        if (template_no >= 0 && template_no < *(const int *)0x2101680)
            cur_game->party_add_template(party_no, template_no, (int)vals[2]);
        else
        {
            char buf[512];
            rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Party Template ID: %d",
                         current_opcode, template_no);
            report_script_error(buf);
        }
    }
    break;
}

case 1649: // party field 0x21c as result
    if (check_party_no((int)vals[1]))
        set_param(local_variables, (long long)cur_game->parties[(int)vals[1]].f21c);
    break;

case 1532: // clear troop inventory
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
    {
        Troop_kind &troop = cur_game->troop_kinds[vals[0]];
        for (int i = 0; i < 96; i++)
            troop.inv[i].item_id = -1;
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

case 1493: // set item probability in merchandise
    if (vals[0] >= 0 && vals[0] < (long long)num_item_kinds)
        item_kinds[vals[0]].field_d08 = (float)vals[1] * 0.01f;
    break;

case 1506: // get troop type
{
    int troop_no = (int)vals[1];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        set_param(local_variables, (long long)(int)(cur_game->troop_kinds[vals[1]].flags & 0xf));
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
    }
    break;
}

case 1508: // troop is wounded
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
    {
        // module_ini_options.m_d0 for the player's troop, otherwise m_cc.
        float limit = *reinterpret_cast<const float *>(
            troop_no == cur_game->player_troop ? 0x448f8b0ULL : 0x448f8acULL);
        res = limit > cur_game->troop_kinds[troop_no].health;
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

case 1513: // add merchandise to troop from faction
{
    int troop_no = (int)vals[0];
    int faction_no = (int)vals[1];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
    {
        if (faction_no >= 0 && faction_no < *(int *)((char *)cur_game + 0x14200))
        {
            _ZN4Game24add_merchandise_to_troopEiiii(cur_game, (int)vals[2], (int)vals[3], troop_no,
                                                    faction_no);
        }
        else
        {
            char buf[512];
            rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Faction ID: %d",
                         current_opcode, faction_no);
            report_script_error(buf);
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

case 1515: // get troop experience
{
    int troop_no = (int)vals[1];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        set_param(local_variables, (long long)cur_game->troop_kinds[troop_no].experience);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
    }
    break;
}

case 1516: // get troop class
{
    int troop_no = (int)vals[1];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        set_param(local_variables, (long long)cur_game->troop_kinds[troop_no].troop_class);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
    }
    break;
}

case 1550: // set troop faction
{
    int troop_no = (int)vals[0];
    int faction_no = (int)vals[1];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
    {
        if (faction_no >= 0 && faction_no < *(int *)((char *)cur_game + 0x14200))
            cur_game->troop_kinds[troop_no].f_284 = faction_no;
        else
        {
            char buf[512];
            rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Faction ID: %d",
                         current_opcode, faction_no);
            report_script_error(buf);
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

case 1608: // get party terrain type
    if (check_party_no((int)vals[1]))
        set_param(local_variables, (long long)cur_game->parties[(int)vals[1]].f5368);
    break;

case 1609: // get party field 0x234
    if (check_party_no((int)vals[1]))
        set_param(local_variables, (long long)cur_game->parties[(int)vals[1]].f234);
    break;

case 1673: // upgrade party members with xp
    if (check_party_no((int)vals[0]) && vals[1] > 0 && (unsigned long long)vals[2] <= 2)
        _ZN4Game21party_upgrade_with_xpEifi(cur_game, (int)vals[0], (float)vals[1], (int)vals[2]);
    break;

case 1681: // get party icon
    if (check_party_no((int)vals[1]))
        set_param(local_variables,
                  (long long) * (unsigned char *)((char *)&cur_game->parties[(unsigned int)vals[1]] +
                                                  0x258));
    break;

case 1699: // agent field_92d4
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        res = cur_mission->agents[(unsigned int)vals[0]].field_92d4 != 0;
    break;
}

case 1693: // agent field_904c is set
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        res = *(int *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x904c) != 0;
    break;
}

case 1520: // raise troop attribute
{
    int troop_no = (int)vals[0];
    if (((bool (*)(int))0x9de0ec)(troop_no) && vals[2] != 0 && (unsigned long long)vals[1] <= 3)
        ((void (*)(void *, int, int))0x1056ee0)(&cur_game->troop_kinds[troop_no], (int)vals[1],
                                               (int)vals[2]);
    break;
}

case 1525: // add troop proficiency points
{
    int troop_no = (int)vals[0];
    if (((bool (*)(int))0x9de0ec)(troop_no) && vals[1] > 0)
    {
        int amount = (int)vals[1];
        if (amount > 99)
            amount = 99;
        if (amount < 0)
            amount = 0;
        cur_game->troop_kinds[troop_no].f2e4 += amount;
    }
    break;
}

case 1641: // set party ai object
    if (check_party_no((int)vals[0]) && (vals[1] == -1 || check_party_no((int)vals[1])))
        *(int *)((char *)&cur_game->parties[(unsigned int)vals[0]] + 0x2c8) = (int)vals[1];
    break;

case 1642: // set party field 0x2cc from position register
    if (check_party_no((int)vals[0]) && check_register_no((int)vals[1]))
        *(rglVec2 *)((char *)&cur_game->parties[(unsigned int)vals[0]] + 0x2cc) =
            *(const rglVec2 *)&basic_game.position_registers[vals[1]];
    break;

case 1665: // get party behavior target when following
    if (check_party_no((int)vals[1]))
    {
        long long value = -1;
        if (cur_game->parties[(unsigned int)vals[1]].behavior == 8)
            value = cur_game->parties[(unsigned int)vals[1]].behavior_target;
        set_param(local_variables, value);
    }
    break;

case 1678: // add particle system to party
    if (check_party_no((int)vals[0]) && ((bool (*)(int))0x9ddc12)((int)vals[1]))
        ((void (*)(Party *, int))0x1061de0)(&cur_game->parties[(unsigned int)vals[0]], vals[1]);
    break;

case 1679: // clear party and map-entity particle systems
    if (check_party_no((int)vals[0]))
    {
        Party &party = cur_game->parties[(unsigned int)vals[0]];
        party.m5410.clear();
        if (party.map_entity)
            party.map_entity->clear_particle_systems();
    }
    break;

case 1697: // inflict casualties to party group (optionally into a prisoner party)
    if (check_party_no((int)vals[0]))
    {
        if (vals[2] != cur_game->main_party && check_party_no((int)vals[2]))
            _ZN4Game33inflict_casualties_to_party_groupEiiP5Party(
                cur_game, (int)vals[0], (int)vals[1],
                &_ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[2]));
        else
            _ZN4Game33inflict_casualties_to_party_groupEiiP5Party(cur_game, (int)vals[0], (int)vals[1], 0);
    }
    break;

case 1698: // distribute party among party group
    if (check_party_no((int)vals[0]) && check_party_no((int)vals[1]))
        ((void (*)(Game *, const Party &, int))0x105eea0)(
            cur_game, cur_game->parties[(unsigned int)vals[0]], vals[1]);
    break;

case 1492: // set all item probabilities
{
    int percent = (int)vals[0];
    if (percent == 0)
        percent = 100;
    float value = (float)percent * 0.01f;
    for (int i = 0; i < num_item_kinds; i++)
        item_kinds[i].field_d08 = value;
    break;
}

case 1685: // get party skill level
{
    int level = 0;
    if (check_party_no((int)vals[1]) && (unsigned long long)vals[2] <= 0x29)
        level = cur_game->parties[(unsigned int)vals[1]].get_skill_level((int)vals[2]);
    set_param(local_variables, (long long)level);
    break;
}

case 1522: // raise troop weapon proficiency
{
    int troop_no = (int)vals[0];
    if (((bool (*)(int))0x9de0ec)(troop_no) && vals[2] > 0 && (unsigned long long)vals[1] <= 6)
        ((void (*)(void *, int, float))0xedf450)(&cur_game->troop_kinds[troop_no], (int)vals[1],
                                               (float)vals[2]);
    break;
}

case 1523: // add to troop weapon proficiency, clamped to 0..1000
    if (((bool (*)(int))0x9de0ec)((int)vals[0]) && vals[2] != 0 && (unsigned long long)vals[1] <= 6)
    {
        float &prof = cur_game->troop_kinds[vals[0]].f2b8[vals[1]];
        float value = prof + (float)(int)vals[2];
        prof = value;
        if (0.0f > value)
            prof = 0.0f;
        else if (value > 1000.0f)
            prof = 1000.0f;
    }
    break;

case 1534: // troop set inventory slot ammo (clears the slot when amount <= 0)
{
    long long slot = vals[1];
    if (((bool (*)(int))0x9de0ec)((int)vals[0]) && slot >= 0 &&
        slot < cur_game->troop_kinds[vals[0]].inv_count() + 10)
    {
        Troop_kind &troop = cur_game->troop_kinds[vals[0]];
        Item &item = slot < 10 ? troop.f_1008[slot] : troop.inv[slot - 10];
        if (vals[2] > 0)
            item.b0 = item.max_ammo() - (int)vals[2];
        else
            item.item_id = -1;
    }
    break;
}

case 1537: // store troop inventory slot remaining ammo
{
    long long slot = vals[2];
    if (((bool (*)(int))0x9de0ec)((int)vals[1]) && slot >= 0 &&
        slot < cur_game->troop_kinds[vals[1]].inv_count() + 10)
    {
        Troop_kind &troop = cur_game->troop_kinds[vals[1]];
        Item &item = slot < 10 ? troop.f_1008[slot] : troop.inv[slot - 10];
        set_param(local_variables, (long long)(item.max_ammo() - item.b0));
    }
    break;
}

case 1538: // store troop inventory slot max ammo
{
    long long slot = vals[2];
    if (((bool (*)(int))0x9de0ec)((int)vals[1]) && slot >= 0 &&
        slot < cur_game->troop_kinds[vals[1]].inv_count() + 10)
    {
        Troop_kind &troop = cur_game->troop_kinds[vals[1]];
        Item &item = slot < 10 ? troop.f_1008[slot] : troop.inv[slot - 10];
        set_param(local_variables, (long long)item.max_ammo());
    }
    break;
}

case 1541: // store troop inventory slot item (or -1)
{
    long long slot = vals[2];
    if (((bool (*)(int))0x9de0ec)((int)vals[1]) && slot >= 0 &&
        slot < cur_game->troop_kinds[vals[1]].inv_count() + 10)
    {
        Troop_kind &troop = cur_game->troop_kinds[vals[1]];
        Item &item = slot < 10 ? troop.f_1008[slot] : troop.inv[slot - 10];
        set_param(local_variables, (long long)item.item_id);
    }
    else
        set_param(local_variables, -1);
    break;
}

case 1543: // troop set inventory slot item
{
    long long slot = vals[1];
    if (((bool (*)(int))0x9de0ec)((int)vals[0]) && slot >= 0 &&
        slot < cur_game->troop_kinds[vals[0]].inv_count() + 10)
    {
        Troop_kind &troop = cur_game->troop_kinds[vals[0]];
        Item &item = slot < 10 ? troop.f_1008[slot] : troop.inv[slot - 10];
        item.assign_item_kind((int)vals[2]);
    }
    break;
}

case 1544: // troop set inventory slot modifier
{
    long long slot = vals[1];
    if (((bool (*)(int))0x9de0ec)((int)vals[0]) && slot >= 0 &&
        slot < cur_game->troop_kinds[vals[0]].inv_count() + 10)
    {
        Troop_kind &troop = cur_game->troop_kinds[vals[0]];
        Item &item = slot < 10 ? troop.f_1008[slot] : troop.inv[slot - 10];
        item.set_modifier((int)vals[2]);
    }
    break;
}

case 1530: // troop add item (into the first free inventory slot)
    if (((bool (*)(int))0x9de0ec)((int)vals[0]) && vals[1] >= 0 && vals[1] < num_item_kinds)
    {
        if (vals[0] == cur_game->player_troop)
            cur_game->add_item_to_player_inventory((int)vals[1], (int)vals[2]);
        else
        {
            Troop_kind &troop = cur_game->troop_kinds[vals[0]];
            int count = troop.inv_count();
            for (int i = 0; i < count; i++)
                if (troop.inv[i].item_id == -1)
                {
                    long long modifier = vals[2];
                    troop.inv[i].assign_item_kind((int)vals[1]);
                    troop.inv[i].set_modifier((int)modifier);
                    break;
                }
        }
    }
    break;

case 1540: // get troop inventory capacity
{
    int troop_no = (int)vals[1];
    if (((bool (*)(int))0x9de0ec)(troop_no))
        set_param(local_variables, (long long)(cur_game->troop_kinds[troop_no].inv_count() + 10));
    else
        set_param(local_variables, 0);
    break;
}

case 1607: // set party field 0x218 low nibble
    if (check_party_no((int)vals[0]))
    {
        Party &party = cur_game->parties[(unsigned int)vals[0]];
        int value = (int)vals[1];
        if (value > 15)
            value = 15;
        if (value < 0)
            value = 0;
        party.f218 = (party.f218 & ~0xf) | value;
    }
    break;

case 1610: // add troops to party
    if (check_party_no((int)vals[0]) && ((bool (*)(int))0x9de0ec)((int)vals[1]) && vals[2] > 0)
        basic_game.registers[0] = cur_game->add_troops_to_party((int)vals[0], (int)vals[1],
                                                                 (int)vals[2], false);
    break;

case 1611: // add prisoners to party
    if (check_party_no((int)vals[0]) && ((bool (*)(int))0x9de0ec)((int)vals[1]) && vals[2] > 0)
        basic_game.registers[0] = cur_game->add_troops_to_party((int)vals[0], (int)vals[1],
                                                                 (int)vals[2], true);
    break;

case 1660: // attach party to party
    if (check_party_no((int)vals[0]) && check_party_no((int)vals[1]))
    {
        cur_game->attach_party_to_party((int)vals[0], (int)vals[1]);
        *(char *)((char *)&cur_game->parties[(unsigned int)vals[0]] + 0x2ac) = 0;
    }
    break;

case 1561: // store troop upgrade path
    if (((bool (*)(int))0x9de0ec)((int)vals[1]) && (unsigned long long)vals[2] <= 1)
    {
        if (vals[2] == 0)
            set_param(local_variables, (long long)(unsigned int)cur_game->troop_kinds[vals[1]].upgrade_troop);
        else
            set_param(local_variables, (long long)(unsigned int)cur_game->troop_kinds[vals[1]].upgrade_troop_2);
    }
    break;

case 1601: // store number of companions in party (members before the first prisoner stack)
    if (check_party_no((int)vals[1]))
    {
        Party &party = cur_game->parties[(unsigned int)vals[1]];
        int total = 0;
        for (int i = 0; i < party.num_stacks && !(party.stacks[i].flags & 1); i++)
            total += party.stacks[i].cur;
        set_param(local_variables, (long long)total);
    }
    break;

case 1650: // store number of companion stacks in party
    if (check_party_no((int)vals[1]))
    {
        Party &party = cur_game->parties[(unsigned int)vals[1]];
        int num_stacks = party.num_stacks;
        int i;
        for (i = 0; i < num_stacks; i++)
            if (party.stacks[i].flags & 1)
                break;
        set_param(local_variables, (long long)i);
    }
    break;

case 1651: // store number of prisoner stacks in party
    if (check_party_no((int)vals[1]))
    {
        Party &party = cur_game->parties[(unsigned int)vals[1]];
        int num_stacks = party.num_stacks;
        int i;
        for (i = 0; i < num_stacks; i++)
            if (party.stacks[i].flags & 1)
                break;
        set_param(local_variables, (long long)(num_stacks - i));
    }
    break;

case 1503: // troop set face keys from the selected multiplayer profile
    if (((bool (*)(int))0x9de0ec)((int)vals[0]))
    {
        long long profile = multiplayer_data.m_0;
        if (profile >= 0)
        {
            const unsigned long long *keys =
                (const unsigned long long *)((char *)multiplayer_data.m_8 + profile * 0x118 + 0xa0);
            Troop_kind &troop = cur_game->troop_kinds[vals[0]];
            troop.face_keys[0] = keys[0];
            troop.face_keys[1] = keys[1];
            troop.face_keys[2] = keys[2];
            troop.face_keys[3] = keys[3];
        }
    }
    break;

case 1602: // store number of heroes in party
    if (check_party_no((int)vals[1]))
    {
        Party &party = cur_game->parties[(unsigned int)vals[1]];
        int total = 0;
        for (int i = 0; i < party.num_stacks; i++)
            if (party.stacks[i].flags & 1)
                total += party.stacks[i].cur;
        set_param(local_variables, (long long)total);
    }
    break;

case 1606: // set party field 0x218 high nibble
    if (check_party_no((int)vals[0]))
    {
        Party &party = cur_game->parties[(unsigned int)vals[0]];
        int value = (int)vals[1];
        if (value > 15)
            value = 15;
        if (value < 0)
            value = 0;
        party.f218 = (party.f218 & ~0xf0) | (value << 4);
    }
    break;

case 1615: // remove troops from party
    basic_game.registers[0] = 0;
    if (check_party_no((int)vals[0]) && ((bool (*)(int))0x9de0ec)((int)vals[1]) && vals[2] > 0)
        basic_game.registers[0] =
            cur_game->remove_troops_from_party((int)vals[0], (int)vals[1], (int)vals[2], false, false);
    break;

case 1638: // store party f340 (percent, rounded)
    if (check_party_no((int)vals[1]))
    {
        float value = 100.0f * cur_game->parties[(unsigned int)vals[1]].f340;
        float floored = floorf(value);
        int rounded = (int)floored;
        if (!(value - floored <= 0.5f))
            ++rounded;
        set_param(local_variables, (long long)rounded);
    }
    break;

case 1639: // set party f340 (percentage, 0..100)
    if (check_party_no((int)vals[0]))
    {
        Party &party = cur_game->parties[(unsigned int)vals[0]];
        int value = (int)vals[1];
        if (value > 100)
            value = 100;
        if (value < 0)
            value = 0;
        party.f340 = (float)value / 100.0f;
    }
    break;

case 1646: // store party f344 (percent, rounded)
    if (check_party_no((int)vals[1]))
    {
        float value = 100.0f * cur_game->parties[(unsigned int)vals[1]].f344;
        float floored = floorf(value);
        int rounded = (int)floored;
        if (!(value - floored <= 0.5f))
            ++rounded;
        set_param(local_variables, (long long)rounded);
    }
    break;

case 1671: // store party f224 (percent, rounded)
    if (check_party_no((int)vals[1]))
    {
        float value = 100.0f * cur_game->parties[(unsigned int)vals[1]].f224;
        float floored = floorf(value);
        int rounded = (int)floored;
        if (!(value - floored <= 0.5f))
            ++rounded;
        set_param(local_variables, (long long)rounded);
    }
    break;

case 1647: // set party f344 (0..9999, scaled by 1/100)
    if (check_party_no((int)vals[0]))
    {
        Party &party = cur_game->parties[(unsigned int)vals[0]];
        int value = (int)vals[1];
        if (value > 9999)
            value = 9999;
        if (value < 0)
            value = 0;
        party.f344 = (float)value / 100.0f;
    }
    break;

case 1555: // troop_set_age
    if (((bool (*)(int))0x9de0ec)((int)vals[0]))
    {
        int age = (int)vals[1];
        if (age > 99)
            age = 99;
        if (age < 0)
            age = 0;
        ((Troop *)&cur_game->troop_kinds[vals[0]])->set_age((float)age * 0.01f);
    }
    break;

case 1631: // party_count_members_of_type
case 1632: // party_count_prisoners_of_type
    if (check_party_no((int)vals[1]) && ((bool (*)(int))0x9de0ec)((int)vals[2]))
        set_param(local_variables, (long long)cur_game->count_troops_in_party((int)vals[2], (int)vals[1],
                                                                              op == 1632));
    break;

case 1505: // troop_set_face_skin
    if (((bool (*)(int))0x9de0ec)((int)vals[0]))
    {
        int skin = 0;
        int value = (int)vals[1];
        if (value >= 0)
            skin = value < (int)face_gen.num_skins ? value : (int)face_gen.num_skins - 1;
        Troop_kind &troop = cur_game->troop_kinds[vals[0]];
        troop.flags = (troop.flags & ~0xfULL) | (unsigned long long)(skin & 0xf);
    }
    break;

case 1529: // troop_remove_gold
    if (vals[1] > 0)
    {
        if (vals[0] == cur_game->player_troop)
            _ZN4Game22remove_gold_from_troopEii(cur_game, (int)vals[1], (int)vals[0]);
        else if (((bool (*)(int))0x9de0ec)((int)vals[0]))
        {
            Troop_kind &troop = cur_game->troop_kinds[vals[0]];
            int gold = (int)troop.gold - (int)vals[1];
            if (gold < 0)
                gold = 0;
            troop.gold = gold;
        }
    }
    break;

case 1616: // remove regular prisoners from party
    basic_game.registers[0] = 0;
    if (check_party_no((int)vals[0]) && ((bool (*)(int))0x9de0ec)((int)vals[1]) && vals[2] > 0)
        basic_game.registers[0] =
            cur_game->remove_troops_from_party((int)vals[0], (int)vals[1], (int)vals[2], true, false);
    break;

case 1619: // remove troops from party (second flag)
    basic_game.registers[0] = 0;
    if (check_party_no((int)vals[0]) && ((bool (*)(int))0x9de0ec)((int)vals[1]) && vals[2] > 0)
        basic_game.registers[0] =
            cur_game->remove_troops_from_party((int)vals[0], (int)vals[1], (int)vals[2], false, true);
    break;

case 1620: // set party faction
    if (check_party_no((int)vals[0]) && ((bool (*)(int))0x9de076)((int)vals[1]))
    {
        cur_game->parties[(unsigned int)vals[0]].f214 = (int)vals[1];
        cur_game->parties[(unsigned int)vals[0]].flag_289 = 1;
    }
    break;

case 1644: // set party timestamp to N hours ago
    if (check_party_no((int)vals[0]))
    {
        Party &party = cur_game->parties[(unsigned int)vals[0]];
        int hours = (int)vals[1];
        if (hours < 0)
            hours = 0;
        party.f5e00 = rgl_cur_msec[party.f5df8] - (long)(int)((float)-hours * 100000.0f);
    }
    break;

case 1652: // store party stack troop
    if (check_party_no((int)vals[1]) && vals[2] >= 0 &&
        vals[2] < _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]).num_stacks)
        set_param(local_variables,
                  (long long)_ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1])
                      .stacks[vals[2]].troop);
    break;

case 1653: // store party stack size
    if (check_party_no((int)vals[1]) && vals[2] >= 0 &&
        vals[2] < _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]).num_stacks)
        set_param(local_variables,
                  (long long)_ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1])
                      .stacks[vals[2]].cur);
    break;

case 1654: // store party stack wounded count
    if (check_party_no((int)vals[1]) && vals[2] >= 0 &&
        vals[2] < _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]).num_stacks)
        set_param(local_variables,
                  (long long)_ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1])
                      .stacks[vals[2]].cap);
    break;

case 1667: // set map event field_108 of the party's event
    if (check_party_no((int)vals[0]) &&
        _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).visibility >= 0)
    {
        unsigned int event_no =
            (unsigned int)_ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).visibility;
        *(float *)((char *)(cur_game->events[event_no >> 4] + (event_no & 0xf)) + 0x108) = (float)vals[1];
    }
    break;

case 1670: // party add experience to stack
    if (check_party_no((int)vals[0]) && vals[1] >= 0 &&
        vals[1] < _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).num_stacks && vals[2] > 0)
        _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0])
            .add_experience_to_stack((int)vals[1], (int)vals[2]);
    break;

case 1501: // troop set name
    if (((bool (*)(int))0x9de0ec)((int)vals[0]))
    {
        int string_no = (int)vals[1];
        if (((bool (*)(int *, int))0x9de162)(&string_no, param_types[1]))
        {
            cur_game->troop_kinds[vals[0]].set_name(
                basic_game.process_text(string_manager.get_string((int)vals[1], param_types[1]), false));
        }
    }
    break;

case 1502: // troop set plural name
    if (((bool (*)(int))0x9de0ec)((int)vals[0]))
    {
        int string_no = (int)vals[1];
        if (((bool (*)(int *, int))0x9de162)(&string_no, param_types[1]))
        {
            cur_game->troop_kinds[vals[0]].set_plural_name(
                basic_game.process_text(string_manager.get_string((int)vals[1], param_types[1]), false));
        }
    }
    break;

case 1605: // party set name
    if (check_party_no((int)vals[0]))
    {
        int string_no = (int)vals[1];
        if (((bool (*)(int *, int))0x9de162)(&string_no, param_types[1]))
        {
            _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).str_170 =
                basic_game.process_text(string_manager.get_string((int)vals[1], param_types[1]), false);
        }
    }
    break;

case 1640: // party set AI target position behaviour field
    if (check_party_no((int)vals[0]))
    {
        if (_ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).behavior == 8 ||
            _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).behavior == 7)
            _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).behavior = 0;
        _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).f2c4 = (int)vals[1];
        _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).f2c0 = 0;
    }
    break;

case 1662: // party rebuild stacks from attached parties of another party
    if (check_party_no((int)vals[0]) && check_party_no((int)vals[1]))
    {
        Party &party = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]);
        party.stacks.resize(32);
        party.num_stacks = 0;
        _ZN4Game28collect_attached_parties_auxEiR5Party(cur_game, (int)vals[0], party);
        party.sort_heroes();
    }
    break;

case 1617: // party clear (the main party keeps the player stack)
    if (check_party_no((int)vals[0]))
    {
        Party &party = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]);
        party.stacks.resize(32);
        party.num_stacks = 0;
        if (vals[0] == cur_game->main_party)
        {
            Party &main_party = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]);
            main_party.stacks.resize(32);
            main_party.num_stacks = 1;
        }
    }
    break;

case 1633: // party get free companions capacity
    if (check_party_no((int)vals[1]))
    {
        int limit = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]).get_limit_companion_members();
        Party &party = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]);
        int count = 0;
        for (int i = 0; i < party.num_stacks; i++)
        {
            if (party.stacks[i].flags & 1)
                break;
            count += party.stacks[i].cur;
        }
        int free = limit - count;
        if (free < 0)
            free = 0;
        set_param(local_variables, (long long)free);
    }
    break;

case 1634: // party get free prisoners capacity
    if (check_party_no((int)vals[1]))
    {
        int limit = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]).get_limit_prisoner_members();
        Party &party = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]);
        int count = 0;
        for (int i = 0; i < party.num_stacks; i++)
            if (party.stacks[i].flags & 1)
                count += party.stacks[i].cur;
        set_param(local_variables, (long long)(limit - count));
    }
    break;

case 1656: // store prisoner stack troop
    if (check_party_no((int)vals[1]))
    {
        Party &party = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]);
        int num_stacks = party.num_stacks;
        int i;
        for (i = 0; i < num_stacks; i++)
            if (party.stacks[i].flags & 1)
                break;
        int stack_no = i + (int)vals[2];
        if (stack_no >= 0 && stack_no < _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]).num_stacks)
            set_param(local_variables, (long long)_ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]).stacks[stack_no].troop);
    }
    break;

case 1657: // store prisoner stack size
    if (check_party_no((int)vals[1]))
    {
        Party &party = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]);
        int num_stacks = party.num_stacks;
        int i;
        for (i = 0; i < num_stacks; i++)
            if (party.stacks[i].flags & 1)
                break;
        int stack_no = i + (int)vals[2];
        if (stack_no >= 0 && stack_no < _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]).num_stacks)
            set_param(local_variables, (long long)_ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]).stacks[stack_no].cur);
    }
    break;

case 1658: // store prisoner stack instance no
    if (check_party_no((int)vals[1]))
    {
        Party &party = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]);
        int num_stacks = party.num_stacks;
        int i;
        for (i = 0; i < num_stacks; i++)
            if (party.stacks[i].flags & 1)
                break;
        int stack_no = i + (int)vals[2];
        if (stack_no >= 0 && stack_no < _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[1]).num_stacks)
        {
            if (vals[1] == cur_game->main_party && stack_no <= 0x1f)
                set_param(local_variables, (long long)cur_game->member_seeds[stack_no][0]);
            else
                set_param(local_variables,
                          (long long)_ZN4Game27get_instance_no_by_party_idEiiii(cur_game, (int)vals[1], stack_no, 0, 0));
        }
    }
    break;

case 1669: // party set name (marks it renamed)
    if (check_party_no((int)vals[0]))
    {
        int string_no = (int)vals[1];
        if (((bool (*)(int *, int))0x9de162)(&string_no, param_types[1]))
            _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).set_name(
                basic_game.process_text(string_manager.get_string((int)vals[1], param_types[1]), false));
    }
    break;

case 1618: // party wound members of a troop (negative heals), clamped to 0..stack size
    if (check_party_no((int)vals[0]))
    {
        for (int i = 0; i < _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).num_stacks; i++)
        {
            if (vals[1] == _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).stacks[i].troop && !(_ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).stacks[i].flags & 1))
            {
                Party_stack &stack = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).stacks[i];
                int wounded = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).stacks[i].cap + (int)vals[2];
                if (wounded > stack.cur)
                    wounded = stack.cur;
                if (wounded < 0)
                    wounded = 0;
                _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).stacks[i].cap = wounded;
                break;
            }
        }
    }
    break;

case 1655: // store party stack instance no
    if (check_party_no((int)vals[1]) && (unsigned long long)vals[2] <= 0x1f)
    {
        if (vals[1] == cur_game->main_party)
            set_param(local_variables, (long long)cur_game->member_seeds[vals[2]][0]);
        else
            set_param(local_variables,
                      (long long)_ZN4Game27get_instance_no_by_party_idEiiii(cur_game, (int)vals[1], (int)vals[2], 0, 0));
    }
    break;
