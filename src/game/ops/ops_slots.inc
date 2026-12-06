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
