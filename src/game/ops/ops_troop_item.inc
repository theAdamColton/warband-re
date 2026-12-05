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
