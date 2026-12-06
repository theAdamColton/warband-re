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
