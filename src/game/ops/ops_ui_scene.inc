// Operation::run opcodes 900..1099 (UI, presentations & scenes).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_ui_scene.inc

case 1019: // disable something (byte @0x40f5b28)
    ((char *)&rgl_full_mode_activated7)[-4] = 0;
    break;

case 1020: // enable something (byte @0x40f5b28)
    ((char *)&rgl_full_mode_activated7)[-4] = 1;
    break;

case 1064: // add xp as reward
    _ZN4Game16add_xp_as_rewardEi(cur_game, (int)vals[0]);
    break;

case 988: // set game field 0x77c
    *(int *)((char *)cur_game + 0x77c) = (int)vals[0];
    break;

case 945: // set presentation overlay id
{
    int overlay = (int)vals[0];
    bool valid = (vals[0] == -1);
    if (!valid && cur_presentation_container != 0 && overlay >= 0)
    {
        unsigned long count = ((unsigned long)((void **)cur_presentation_container)[1] -
                               (unsigned long)((void **)cur_presentation_container)[0]) /
                              8;
        valid = (unsigned long)overlay < count;
    }
    if (!valid)
        valid = ((bool (*)(int *))0x9de3a3)(&overlay);
    if (valid)
        *(int *)((char *)cur_presentation_container + 0x40) = overlay;
    break;
}

case 960: // set game field 0x197f4
    if (cur_game != 0)
        *(int *)((char *)cur_game + 0x197f4) = (vals[0] == 0);
    break;
