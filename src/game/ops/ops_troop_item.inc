// Operation::run opcodes 1400..1699 (troops & items).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_troop_item.inc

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
        void _ZN5Troop14sort_inventoryEv(Troop *);
        _ZN5Troop14sort_inventoryEv((Troop *)&cur_game->troop_kinds[vals[0]]);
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
        void _ZN4Game24add_merchandise_to_troopEiiii(Game *, int, int, int, int);
        _ZN4Game24add_merchandise_to_troopEiiii(cur_game, (int)vals[1], (int)vals[2], troop_no, -1);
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
            void _ZN4Game17add_gold_to_troopEii(Game *, int, int);
            _ZN4Game17add_gold_to_troopEii(cur_game, (int)vals[1], troop_no);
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
        void _ZN5Troop11equip_slotsEiibb(Troop_kind *, int, int, bool, bool);
        _ZN5Troop11equip_slotsEiibb(&cur_game->troop_kinds[vals[0]], -1, 0, false, false);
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
