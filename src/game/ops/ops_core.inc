// Operation::run opcodes 30..499 (core comparisons, control, misc).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_core.inc

case 30: // ge
    res = (vals[0] >= vals[1]);
    break;

case 31: // eq
    res = (vals[0] == vals[1]);
    break;

case 44: // in_meta_mission
    res = *(bool *)((char *)&conversation_man + 0x54030);
    break;

case 250: // not full mode
    res = (rgl_full_mode_activated == 0);
    break;

case 255: // edit mode
    res = (rgl_config.edit_mode != 0);
    break;

case 418: // multiplayer mode is client?
    res = (basic_game.mode == 2);
    break;

case 419: // multiplayer mode is active?
    res = (basic_game.mode != 0);
    break;

case 53: // rgl_config.m_0xd0
    res = (rgl_config.m_0xd0 != 0);
    break;

case 78: // clear queued key codes
    *(void **)rgl_keys.pad_c40 = rgl_keys.m_at_0xc38;
    break;

case 70: // key is down?
{
    if ((unsigned long long)vals[0] > 0xff)
        break;
    if (cur_game != 0 && cur_game->m_19630 != 0)
    {
        res = false;
        break;
    }
    res = (rgl_keys.down[(int)vals[0]] != 0);
    break;
}

case 37: // mission context is campaign?
    res = ((context & 0x30001) == 1);
    break;

case 32: // gt
    res = (vals[0] > vals[1]);
    break;

case 33: // is_between
    res = (vals[0] >= vals[1] && vals[0] < vals[2]);
    break;

case 50: // store_repeat_object
    set_param(local_variables, (long long)cur_game->conv_sentence_option);
    break;

case 61: // conversation active?
    res = (cur_game->field_14174 != 0);
    break;

case 62: // set third person view
    if ((long long)cur_game->field_14174 != vals[0])
    {
        cur_game->field_14174 = (int)vals[0];
        cur_mission->reset_first_third_person_view();
    }
    break;

case 417: // multiplayer mode is server?
    res = (basic_game.mode == 2 || basic_game.mode == 3);
    break;

case 39: // battle attachments active?
    res = (*(int *)((char *)cur_game + 0x141c0) != 0);
    break;

case 42: // inventory window active?
    res = (game_screen.active_windows().back() == 0xc);
    break;

case 55: // set_param constant 9999
    set_param(local_variables, 0x270f);
    break;

case 110: // main party has troop
{
    bool found = false;
    for (long long i = 0;
         _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)cur_game->main_party).num_stacks > (int)i; i++)
        if (_ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)cur_game->main_party).stacks[i].troop ==
            vals[0])
            found = true;
    res = found;
    break;
}

case 400: // set_param constant 250
    set_param(local_variables, 0xfa);
    break;

case 260: // rgl_config.m_at_0x54
    set_param(local_variables, (long long)rgl_config.m_at_0x54);
    break;

case 261: // rgl_config.m_at_0x54
    if ((unsigned long long)vals[0] <= 2)
        rgl_config.m_at_0x54 = (int)vals[0];
    break;

case 262: // rgl_config.m_at_0x58
    set_param(local_variables, (long long)rgl_config.m_at_0x58);
    break;

case 263: // rgl_config.m_at_0x58
    if ((unsigned long long)vals[0] <= 2)
        rgl_config.m_at_0x58 = (int)vals[0];
    break;

case 265: // rgl_config.m_at_0x48
    if ((unsigned long long)vals[0] <= 2)
        rgl_config.m_at_0x48 = (int)vals[0];
    break;

case 267: // rgl_config.m_at_0x4c
    if ((unsigned long long)vals[0] <= 2)
        rgl_config.m_at_0x4c = (int)vals[0];
    break;

case 269: // rgl_config.m_at_0x50
    if ((unsigned long long)vals[0] <= 4)
        rgl_config.m_at_0x50 = (int)vals[0];
    break;

case 264: // set_param rgl_config.m_at_0x48
    set_param(local_variables, rgl_config.m_at_0x48);
    break;

case 266: // set_param rgl_config.m_at_0x4c
    set_param(local_variables, rgl_config.m_at_0x4c);
    break;

case 268: // set_param rgl_config.m_at_0x50
    set_param(local_variables, rgl_config.m_at_0x50);
    break;

case 424: // set_param rgl_config.m_at_0x4c
    set_param(local_variables, rgl_config.m_at_0x4c);
    break;

case 475: // set_param network_manager.m_at_0x20
    set_param(local_variables, *(int *)((char *)&network_manager + 0x20));
    break;

case 476: // set_param network_manager.m_at_0x24
    set_param(local_variables, *(int *)((char *)&network_manager + 0x24));
    break;

case 451: // set team slot field at multiplayer_data+0x108
{
    unsigned team_no = (unsigned)vals[0];
    if (basic_game.mode == 0 || team_no > 1)
    {
        char buf[0x200];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Team ID: %d", current_opcode,
                     team_no);
        report_script_error(buf);
    }
    else
        *(int *)((char *)&multiplayer_data + (long long)vals[0] * 0x14 + 0x108) = (int)vals[1];
    break;
}

case 456: // set team slot field at multiplayer_data+0x110
{
    unsigned team_no = (unsigned)vals[0];
    if (basic_game.mode == 0 || team_no > 1)
    {
        char buf[0x200];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Team ID: %d", current_opcode,
                     team_no);
        report_script_error(buf);
    }
    else
        *(int *)((char *)&multiplayer_data + (long long)vals[0] * 0x14 + 0x110) = (int)vals[1];
    break;
}

case 450: // set_param team slot field at multiplayer_data+0x108
{
    unsigned team_no = (unsigned)vals[1];
    if (basic_game.mode == 0 || team_no > 1)
    {
        char buf[0x200];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Team ID: %d", current_opcode,
                     team_no);
        report_script_error(buf);
    }
    else
        set_param(local_variables,
                  (long long)*(int *)((char *)&multiplayer_data + (long long)vals[1] * 0x14 + 0x108));
    break;
}

case 452: // set_param team slot field at multiplayer_data+0x10c
{
    unsigned team_no = (unsigned)vals[1];
    if (basic_game.mode == 0 || team_no > 1)
    {
        char buf[0x200];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Team ID: %d", current_opcode,
                     team_no);
        report_script_error(buf);
    }
    else
        set_param(local_variables,
                  (long long)*(int *)((char *)&multiplayer_data + (long long)vals[1] * 0x14 + 0x10c));
    break;
}

case 453: // set team slot field at multiplayer_data+0x10c
{
    unsigned team_no = (unsigned)vals[0];
    if (basic_game.mode == 0 || team_no > 1)
    {
        char buf[0x200];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Team ID: %d", current_opcode,
                     team_no);
        report_script_error(buf);
    }
    else if (vals[1] >= 0)
        *(int *)((char *)&multiplayer_data + (long long)vals[0] * 0x14 + 0x10c) = (int)vals[1];
    break;
}

case 455: // set_param team slot field at multiplayer_data+0x110
{
    unsigned team_no = (unsigned)vals[1];
    if (basic_game.mode == 0 || team_no > 1)
    {
        char buf[0x200];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Team ID: %d", current_opcode,
                     team_no);
        report_script_error(buf);
    }
    else
        set_param(local_variables,
                  (long long)*(int *)((char *)&multiplayer_data + (long long)vals[1] * 0x14 + 0x110));
    break;
}

case 477: // set network_manager.m_at_0x2c
    if (basic_game.mode != 0 && (unsigned long long)vals[0] <= 1)
        *(int *)((char *)&network_manager + 0x2c) = (int)vals[0];
    break;

case 484: // set server password (when it is a valid password)
{
    if (basic_game.mode == 0)
        break;
    int string_no = (int)vals[0];
    if (((bool (*)(int *, int))0x9de162)(&string_no, param_types[0]))
    {
        rglString password = string_manager.get_string((int)vals[0], param_types[0]);
        if (basic_game.is_valid_password(password))
            *(rglString *)0x40f3348 = password;
    }
    break;
}

case 486: // set network_manager.m_at_0x18
    if (basic_game.mode != 0)
        *(int *)((char *)&network_manager + 0x18) = (vals[0] != 0);
    break;

case 370: // set_param achievement stat
    set_param(local_variables,
              (long long)achievement_manager.get_achievement_stat((int)vals[1], (int)vals[2]));
    break;

case 371: // set achievement stat
    achievement_manager.set_achievement_stat((int)vals[0], (int)vals[1], (int)vals[2]);
    break;

case 372: // unlock achievement
    if ((unsigned long long)vals[0] <= 0x50)
        achievement_manager.unlock_achievement((int)vals[0]);
    break;

case 481: // set network_manager.m_at_0x8
    if (basic_game.mode != 0 && (unsigned long long)vals[0] <= 1)
        *(int *)((char *)&network_manager + 0x8) = (int)vals[0];
    break;

case 494: // set network_manager.m_at_0x28
    if (basic_game.mode != 0 && (unsigned long long)vals[0] <= 1)
        *(int *)((char *)&network_manager + 0x28) = (int)vals[0];
    break;

case 496: // set network_manager.m_at_0x10
    if (basic_game.mode != 0 && (unsigned long long)vals[0] <= 0x64)
        *(int *)((char *)&network_manager + 0x10) = (int)vals[0];
    break;

case 498: // set network_manager.m_at_0xc
    if (basic_game.mode != 0 && (unsigned long long)vals[0] <= 0x64)
        *(int *)((char *)&network_manager + 0xc) = (int)vals[0];
    break;

case 478: // set_param network_manager.m_at_0x1c
    if (basic_game.mode != 0)
        set_param(local_variables, (long long)*(int *)((char *)&network_manager + 0x1c));
    break;

case 480: // set_param network_manager.m_at_0x8
    if (basic_game.mode != 0)
        set_param(local_variables, *(int *)((char *)&network_manager + 0x8));
    break;

case 482: // set_param network_manager.m_at_0x14
    if (basic_game.mode != 0)
        set_param(local_variables, *(int *)((char *)&network_manager + 0x14));
    break;

case 487: // set_param network_manager.m_at_0x0
    if (basic_game.mode != 0)
        set_param(local_variables, *(int *)((char *)&network_manager + 0x0));
    break;

case 490: // set_param multiplayer_data.m_at_0xfc
    if (basic_game.mode != 0)
        set_param(local_variables, *(int *)((char *)&multiplayer_data + 0xfc));
    break;

case 495: // set_param network_manager.m_at_0x10
    if (basic_game.mode != 0)
        set_param(local_variables, *(int *)((char *)&network_manager + 0x10));
    break;

case 497: // set_param network_manager.m_at_0xc
    if (basic_game.mode != 0)
        set_param(local_variables, *(int *)((char *)&network_manager + 0xc));
    break;

case 491: // set fields at multiplayer_data+0xfc/+0x100
    if (basic_game.mode != 0 && (unsigned long long)(vals[0] - 2) <= 0xc6)
    {
        *(int *)((char *)&multiplayer_data + 0xfc) = (int)vals[0];
        *(int *)((char *)&multiplayer_data + 0x100) = (int)vals[0];
    }
    break;

case 47: // set_player_troop
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        cur_game->player_troop = troop_no;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
    }
    break;
}

case 270: // set_param rgl_config.m_at_0x84 scaled by 1000
    set_param(local_variables, (long long)(int)(1000.0f * rgl_config.m_at_0x84));
    break;

case 271: // set rgl_config.m_at_0x84 from battle size (scaled by 1000)
    if ((unsigned long long)vals[0] <= 0x3e8)
        rgl_config.m_at_0x84 = (float)vals[0] * 0.001f;
    break;

case 499: // set_param network_manager.m_at_0x2c
    if (basic_game.mode != 0)
        set_param(local_variables, *(int *)((char *)&network_manager + 0x2c));
    break;

case 485: // set_param network_manager.m_at_0x18
    if (basic_game.mode != 0)
        set_param(local_variables, *(int *)((char *)&network_manager + 0x18));
    break;

case 493: // set_param network_manager.m_at_0x28
    if (basic_game.mode != 0)
        set_param(local_variables, *(int *)((char *)&network_manager + 0x28));
    break;

case 388: // send module client message / run module game script
    if (basic_game.mode != 1)
        cur_game->run_game_script_6_vals(0x27, multiplayer_data.local_player_slot, (int)vals[0], 0, 0, 0, 0);
    else
    {
        MPL_event event;
        unsigned int module_no = (unsigned int)vals[0];
        _ZN15Network_manager25get_module_client_messageER9MPL_eventRKj(&network_manager, event,
                                                                       module_no);
        _ZN14Network_player17add_event_to_sendERK9MPL_event(multiplayer_data.players, event);
    }
    break;

case 389: // send module client int / run module game script with two params
    if (basic_game.mode == 1)
    {
        MPL_event event;
        unsigned int module_no = (unsigned int)vals[0];
        int value = (int)vals[1];
        _ZN15Network_manager21get_module_client_intER9MPL_eventRKjRKi(&network_manager, event, module_no,
                                                                      value);
        _ZN14Network_player17add_event_to_sendERK9MPL_event(multiplayer_data.players, event);
    }
    else
        cur_game->run_game_script_6_vals(0x27, multiplayer_data.local_player_slot, (int)vals[0],
                                         (int)vals[1], 0, 0, 0);
    break;

case 390: // send module client two ints / run module game script with three params
    if (basic_game.mode == 1)
    {
        MPL_event event;
        unsigned int module_no = (unsigned int)vals[0];
        int value1 = (int)vals[1];
        int value2 = (int)vals[2];
        _ZN15Network_manager23get_module_client_2_intER9MPL_eventRKjRKiS5_(
            &network_manager, event, module_no, value1, value2);
        _ZN14Network_player17add_event_to_sendERK9MPL_event(multiplayer_data.players, event);
    }
    else
        cur_game->run_game_script_6_vals(0x27, multiplayer_data.local_player_slot, (int)vals[0],
                                         (int)vals[1], (int)vals[2], 0, 0);
    break;

case 420: // initialize team relations
{
    char *mission = (char *)cur_mission;
    for (int i = 0; i < 8; i++)
    {
        int relation = (*(int *)(mission + 0xc648 + i * 0x40) == 7) ? 0 : -1;
        for (int j = 0; j < 8; j++)
            *(int *)(mission + 0xc64c + i * 0x40 + j * 4) = relation;
    }
    break;
}

case 103: // conversation party can join main party
{
    int party_no = *(int *)((char *)&conversation_man + 0x18);
    res = party_no >= 0 && _ZNK4Game20party_can_join_partyEiib(cur_game, party_no,
                                                               cur_game->main_party, false);
    break;
}

case 104: // conversation partner can join main party
{
    int party_no = *(int *)((char *)&conversation_man + 0x18);
    res = party_no >= 0 && _ZNK4Game20party_can_join_partyEiib(cur_game, party_no,
                                                               cur_game->main_party, true);
    break;
}

case 438: // set res from active player's bool field at 0xf558
{
    int player_no = (int)vals[0];
    bool valid = basic_game.mode != 0 && (unsigned)player_no <= 0xf9 &&
                 multiplayer_data.players[player_no].status == 2;
    if (!valid)
        valid = ((bool (*)(const int *))0x9de319)(&player_no);
    if (valid)
    {
        unsigned char value =
            *(unsigned char *)((char *)&multiplayer_data.players[0] + vals[0] * 0x103c8 + 0xf558);
        res = current_opcode < 0 ? (value == 1) : (value != 0);
    }
    break;
}

case 90: // store player morale
    set_param(local_variables, (long long)(int)(cur_game->field_144ac * 100.0));
    break;

case 92: // store player honor/other float
    set_param(local_variables, (long long)(int)(cur_game->field_144b0 * 100.0));
    break;

case 91: // set player morale
{
    int value = (int)vals[0];
    if (value > 99)
        value = 99;
    if (value < 0)
        value = 0;
    cur_game->field_144ac = (float)value * 0.01f;
    break;
}

case 93: // set player honor/other float
{
    int value = (int)vals[0];
    if (value > 99)
        value = 99;
    if (value < 0)
        value = 0;
    cur_game->field_144b0 = (float)value * 0.01f;
    break;
}

case 131: // party is active/valid?
    if (check_party_no((int)vals[0]))
        res = (*(int *)((char *)&cur_game->parties[(unsigned int)vals[0]] + 0x300) == 8);
    break;

case 152: // troop is not wounded?
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        res = (*(int *)((char *)&cur_game->troop_kinds[troop_no] + 0x1048) >= 0);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
        res = false;
    }
    break;
}

case 153: // troop has flag bit 26
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        res = (*(unsigned long long *)((char *)cur_game->troop_kinds + vals[0] * 0x1070 + 0x268) >> 26) &
              1;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
        res = false;
    }
    break;
}

case 154: // troop has flag bit 24
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        res = (*(unsigned long long *)((char *)cur_game->troop_kinds + vals[0] * 0x1070 + 0x268) >> 24) &
              1;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
        res = false;
    }
    break;
}

case 200: // check_quest_active
{
    int quest_no = (int)vals[0];
    if (quest_no >= 0 && quest_no < *(int *)((char *)cur_game + 0x14220))
        res = (*(int *)((char *)cur_game->quests + vals[0] * 0xda0 + 0x398) >> 8) & 1;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Quest ID: %d", current_opcode,
                     quest_no);
        report_script_error(buf);
    }
    break;
}

case 201: // check_quest_finished
{
    int quest_no = (int)vals[0];
    if (quest_no >= 0 && quest_no < *(int *)((char *)cur_game + 0x14220))
        res = (*(int *)((char *)cur_game->quests + vals[0] * 0xda0 + 0x398) >> 9) & 1;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Quest ID: %d", current_opcode,
                     quest_no);
        report_script_error(buf);
    }
    break;
}

case 202: // check_quest_succeeded
{
    int quest_no = (int)vals[0];
    if (quest_no >= 0 && quest_no < *(int *)((char *)cur_game + 0x14220))
        res = (*(int *)((char *)cur_game->quests + vals[0] * 0xda0 + 0x398) >> 10) & 1;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Quest ID: %d", current_opcode,
                     quest_no);
        report_script_error(buf);
    }
    break;
}

case 203: // check_quest_failed
{
    int quest_no = (int)vals[0];
    if (quest_no >= 0 && quest_no < *(int *)((char *)cur_game + 0x14220))
        res = (*(int *)((char *)cur_game->quests + vals[0] * 0xda0 + 0x398) >> 11) & 1;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Quest ID: %d", current_opcode,
                     quest_no);
        report_script_error(buf);
    }
    break;
}

case 204: // check_quest_declined
{
    int quest_no = (int)vals[0];
    if (quest_no >= 0 && quest_no < *(int *)((char *)cur_game + 0x14220))
        res = (*(int *)((char *)cur_game->quests + vals[0] * 0xda0 + 0x398) >> 12) & 1;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Quest ID: %d", current_opcode,
                     quest_no);
        report_script_error(buf);
    }
    break;
}

case 401: // active player without an agent yet
    res = (unsigned long long)vals[0] <= 0xf9 && multiplayer_data.players[vals[0]].status == 2 &&
          multiplayer_data.players[vals[0]].field_f398 == 1;
    break;

case 415: // set_param local player slot (-1 outside multiplayer)
    if (basic_game.mode != 0 && multiplayer_data.local_player_slot >= 0)
        set_param(local_variables, (long long)multiplayer_data.local_player_slot);
    else
        set_param(local_variables, -1LL);
    break;

case 432: // set active player's short field at 0xf510
{
    int player_no = (int)vals[0];
    if (((bool (*)(const int *))0x9de378)(&player_no))
        *(short *)((char *)&multiplayer_data.players[0] + (long long)vals[0] * 0x103c8 + 0xf510) =
            (short)vals[1];
    break;
}

case 434: // set active player's short field at 0xf512
{
    int player_no = (int)vals[0];
    if (((bool (*)(const int *))0x9de378)(&player_no))
        *(short *)((char *)&multiplayer_data.players[0] + (long long)vals[0] * 0x103c8 + 0xf512) =
            (short)vals[1];
    break;
}

case 436: // set active player's short field at 0xf514
{
    int player_no = (int)vals[0];
    if (((bool (*)(const int *))0x9de378)(&player_no))
        *(short *)((char *)&multiplayer_data.players[0] + (long long)vals[0] * 0x103c8 + 0xf514) =
            (short)vals[1];
    break;
}

case 458: // set_param team slot field at multiplayer_data+0x114
{
    if (basic_game.mode != 0 && (unsigned long long)vals[1] <= 1)
        set_param(local_variables,
                  (long long)*(int *)((char *)&multiplayer_data + (long long)vals[1] * 0x14 + 0x114));
    break;
}

case 479: // change server settings (max players, etc.)
{
    if (basic_game.mode != 0 && (unsigned long long)vals[0] <= 4)
    {
        int value = (int)vals[0];
        ((void (*)(void *, const int &, const int &, const int &))0xea25c0)(
            (char *)&network_manager + 0xf0, *(const int *)((char *)&network_manager + 0x14),
            *(const int *)((char *)&network_manager + 0x0), value);
    }
    break;
}

case 430: // active player's int field at 0xf1b0 > 2 (not in mode 3)
{
    if (basic_game.mode != 3)
    {
        int player_no = (int)vals[0];
        if (((bool (*)(const int *))0x9de378)(&player_no))
            res = *(int *)((char *)&multiplayer_data.players[0] + (long long)vals[0] * 0x103c8 + 0xf1b0) >
                  2;
    }
    break;
}

case 77: // push a key code onto the queued-key vector
    if ((unsigned long long)vals[0] <= 0xff)
    {
        int value = (int)vals[0];
        int *end = *(int **)((char *)&rgl_keys + 0xc40);
        if (end == *(int **)((char *)&rgl_keys + 0xc48))
            _ZNSt6vectorIiSaIiEE19_M_emplace_back_auxIIiEEEvDpOT_((char *)&rgl_keys + 0xc38,
                                                                  &value);
        else
        {
            if (end)
                *end = value;
            *(int **)((char *)&rgl_keys + 0xc40) = end + 1;
        }
    }
    break;

case 71: // key pressed this frame
    if ((unsigned long long)vals[0] <= 0xff)
    {
        int key = (int)vals[0];
        res = (cur_game == 0 || cur_game->m_19630 == 0) && rgl_keys.down[key] != 0 &&
              rgl_keys.was_down[key] == 0;
    }
    break;

case 391: // send module client 3 int / run module game script
    if (basic_game.mode != 1)
        cur_game->run_game_script_6_vals(0x27, multiplayer_data.local_player_slot, (int)vals[0],
                                         (int)vals[1], (int)vals[2], (int)vals[3], 0);
    else
    {
        MPL_event event;
        unsigned int module_no = (unsigned int)vals[0];
        _ZN15Network_manager23get_module_client_3_intER9MPL_eventRKjRKiS5_S5_(
            &network_manager, event, module_no, (int)vals[1], (int)vals[2], (int)vals[3]);
        _ZN14Network_player17add_event_to_sendERK9MPL_event(multiplayer_data.players, event);
    }
    break;

case 392: // send module client 4 int / run module game script
    if (basic_game.mode != 1)
        cur_game->run_game_script_6_vals(0x27, multiplayer_data.local_player_slot, (int)vals[0],
                                         (int)vals[1], (int)vals[2], (int)vals[3], (int)vals[4]);
    else
    {
        MPL_event event;
        unsigned int module_no = (unsigned int)vals[0];
        _ZN15Network_manager23get_module_client_4_intER9MPL_eventRKjRKiS5_S5_S5_(
            &network_manager, event, module_no, (int)vals[1], (int)vals[2], (int)vals[3],
            (int)vals[4]);
        _ZN14Network_player17add_event_to_sendERK9MPL_event(multiplayer_data.players, event);
    }
    break;

case 483: // set the server settings value in network_manager.f14
    if (basic_game.mode != 0 && (unsigned long long)vals[0] <= 3)
    {
        int value = (int)vals[0];
        _ZN14Server_network36process_server_settings_change_eventERKiS1_S1_(
            (void *)((char *)&network_manager + 0xf0), value, *(int *)((char *)&network_manager + 0),
            *(int *)((char *)&network_manager + 0x1c));
    }
    break;

case 488: // set the server settings value in network_manager.f0
    if (basic_game.mode != 0 && (unsigned long long)vals[0] <= 3)
    {
        int value = (int)vals[0];
        _ZN14Server_network36process_server_settings_change_eventERKiS1_S1_(
            (void *)((char *)&network_manager + 0xf0),
            *(int *)((char *)&network_manager + 0x14), value,
            *(int *)((char *)&network_manager + 0x1c));
    }
    break;

case 410: // player buy item
{
    int player_no = (int)vals[0];
    if (((bool (*)(int *))0x9de378)(&player_no) && (unsigned long long)vals[1] <= 8 &&
        ((bool (*)(int))0x9de007)((int)vals[2]))
    {
        int item_no = (int)vals[2];
        int slot = (int)vals[1];
        _ZN14Network_player8buy_itemERKiS1_(&multiplayer_data.players[vals[0]], slot, item_no);
    }
    break;
}

case 411: // set_param local player's team
    if (basic_game.mode != 0 && multiplayer_data.local_player_slot >= 0)
        set_param(local_variables,
                  (long long)multiplayer_data.players[multiplayer_data.local_player_slot].team);
    break;

case 412: // set_param local player's troop
    if (basic_game.mode != 0 && multiplayer_data.local_player_slot >= 0)
        set_param(local_variables,
                  (long long)multiplayer_data.players[multiplayer_data.local_player_slot].field_f390);
    break;

case 414: // set_param local player's field at 0xf394
    if (basic_game.mode != 0 && multiplayer_data.local_player_slot >= 0)
        set_param(local_variables,
                  (long long)*(int *)((char *)&multiplayer_data.players[0] +
                                      (long long)multiplayer_data.local_player_slot * 0x103c8 + 0xf394));
    break;

case 426: // set mission team's scene prop
{
    unsigned team_no = (unsigned)vals[0];
    if (basic_game.mode == 0 || team_no > 1)
    {
        char buf[0x200];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Team ID: %d", current_opcode,
                     team_no);
        report_script_error(buf);
        break;
    }
    if (vals[1] != -1)
    {
        int scene_prop_no = (int)vals[1];
        if (scene_prop_no < 0 || num_mob_kinds <= scene_prop_no)
        {
            char buf[0x200];
            rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Scene_prop ID: %d",
                         current_opcode, scene_prop_no);
            report_script_error(buf);
            break;
        }
    }
    *(int *)((char *)cur_mission + vals[0] * 4 + 0x42c) = (int)vals[1];
    break;
}

case 429: // set player field at 0xf1b0
{
    int player_no = (int)vals[0];
    bool valid = !(basic_game.mode == 0 || (unsigned)player_no > 0xf9 ||
                   multiplayer_data.players[player_no].status != 2);
    if (!valid)
        valid = ((bool (*)(const int *))0x9de319)(&player_no);
    if (valid)
        *(int *)((char *)&multiplayer_data.players[0] + vals[0] * 0x103c8 + 0xf1b0) =
            (unsigned long long)vals[1] < 1 ? 1 : 3;
    break;
}

case 409: // set player spawn entry
{
    int player_no = (int)vals[0];
    bool valid = !(basic_game.mode == 0 || (unsigned)player_no > 0xf9 ||
                   multiplayer_data.players[player_no].status != 2);
    if (!valid)
        valid = ((bool (*)(const int *))0x9de319)(&player_no);
    if (valid && (unsigned long long)vals[1] <= 0x7f)
    {
        Network_player &player = multiplayer_data.players[vals[0]];
        player.field_f381 = 1;
        player.field_f39c = (int)vals[1];
    }
    break;
}
case 442: // set_param player's troop-table index base
{
    int player_no = (int)vals[1];
    if (((bool (*)(const int *))0x9de378)(&player_no))
        set_param(local_variables,
                  (long long)*(unsigned int *)((char *)&multiplayer_data.players[0] +
                                               (long long)vals[1] * 0x103c8 + 0xf2e8));
    break;
}

case 402: // set_param player's team
{
    int player_no = (int)vals[1];
    if (((bool (*)(const int *))0x9de378)(&player_no))
        set_param(local_variables,
                  (long long)*(int *)((char *)&multiplayer_data.players[0] +
                                      (long long)vals[1] * 0x103c8 + 0xf38c));
    break;
}

case 403: // player change team (server side)
{
    int player_no = (int)vals[0];
    if (((bool (*)(const int *))0x9de378)(&player_no) && basic_game.mode != 0)
    {
        long long team_no = vals[1];
        if (multiplayer_data.players[vals[0]].team != team_no &&
            (unsigned long long)team_no <= 3)
        {
            int player = (int)vals[0];
            int team = (int)team_no;
            ((Server_network *)((char *)&network_manager + 0xf0))->process_team_change_event(player, team);
        }
    }
    break;
}

case 404: // set_param player's troop
{
    int player_no = (int)vals[1];
    if (((bool (*)(const int *))0x9de378)(&player_no))
        set_param(local_variables,
                  (long long)*(int *)((char *)&multiplayer_data.players[0] +
                                      (long long)vals[1] * 0x103c8 + 0xf390));
    break;
}

case 106: // main party has room for vals[0] more prisoners
    if (vals[0] > 0)
    {
        long long limit =
            _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)cur_game->main_party).get_limit_prisoner_members();
        Party &party = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)cur_game->main_party);
        int count = 0;
        for (int i = 0; i < party.num_stacks; i++)
            if (party.stacks[i].flags & 1)
                count += party.stacks[i].cur;
        res = limit >= count + vals[0];
    }
    break;

case 108: // terminate the party's map event
    if (check_party_no((int)vals[0]) &&
        _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).visibility >= 0)
    {
        // Party+0x230 holds the index of the map event the party is attached to here.
        unsigned int event_no =
            (unsigned int)_ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]).visibility;
        (cur_game->events[event_no >> 4] + (event_no & 0xf))->terminate();
    }
    break;

case 470: // set map info (alternative slot): mission template, scene, word
    if (((bool (*)(int))0x9ddb9c)((int)vals[1]) && ((bool (*)(int))0x9ddb2d)((int)vals[0]))
    {
        *(char *)0x40f30f0 = 1;
        *(int *)0x40f30d4 = (int)vals[2];
        *(int *)0x40f30dc = (int)vals[1];
        *(int *)0x40f30e4 = (int)vals[0];
        if ((unsigned int)(basic_game.mode - 2) <= 1)
        {
            vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
            *(int *)0x40f30e0 = (int)((vc_rand_seed >> 0x10) & 0x7fff);
        }
    }
    break;

case 150: // player has item
{
    Troop_kind &troop = cur_game->troop_kinds[cur_game->player_troop];
    res = false;
    for (int i = 0; i < troop.inv_count(); i++)
        if (troop.inv[i].item_id == vals[0])
            res = true;
    break;
}

case 427: // set mission scene prop slot (-1 clears)
    if ((unsigned long long)vals[0] <= 0x13)
    {
        if (vals[1] != -1)
        {
            int object_no = (int)vals[1];
            if (!((bool (*)(int *))0x9de64d)(&object_no))
                break;
        }
        ((int *)((char *)cur_mission + 0x44c))[vals[0]] = (int)vals[1];
    }
    break;

case 457: // set map info faction (attacker or defender)
    if (basic_game.mode != 0 && (unsigned long long)vals[0] <= 1 &&
        ((bool (*)(int))0x9de076)((int)vals[1]))
        ((int *)0x40f30e8)[vals[0]] = (int)vals[1];
    break;

case 75: // mouse_get_position
    if (check_register_no((int)vals[0]))
    {
        rglVec3 &origin = basic_game.position_registers[vals[0]].o;
        origin.x = rgl_window_manager.m_mouse_pos.x;
        origin.y = rgl_window_manager.m_mouse_pos.y;
        origin.z = 0;
    }
    break;

case 107: // party_can_join_party
    if (check_party_no((int)vals[0]) && check_party_no((int)vals[1]))
        res = _ZNK4Game20party_can_join_partyEiib(cur_game, (int)vals[0], (int)vals[1], vals[2] != 0);
    else
        res = false;
    break;
case 407: // set_param player field at 0xf394
{
    int player_no = (int)vals[1];
    if (((bool (*)(int *))0x9de378)(&player_no))
        set_param(local_variables,
                  (long long)*(int *)((char *)&multiplayer_data.players[0] + vals[1] * 0x103c8 + 0xf394));
    break;
}

case 416: // clear the scene and tell the clients still on the map
{
    _ZN7Mission11clear_sceneEv(cur_mission);
    if ((unsigned)(basic_game.mode - 2) > 1)
        break;
    MPL_event event;
    _ZN15Network_manager21get_clear_scene_eventER9MPL_event(&network_manager, event);
    _ZN14Server_network33broadcast_event_to_players_on_mapERK9MPL_event((char *)&network_manager + 0xf0,
                                                                        event);
    break;
}

case 423: // set_param player field at 0xf2ec
{
    int player_no = (int)vals[1];
    if (((bool (*)(int *))0x9de378)(&player_no))
        set_param(local_variables,
                  (long long)*(int *)((char *)&multiplayer_data.players[0] + vals[1] * 0x103c8 + 0xf2ec));
    break;
}

case 431: // set_param player field at 0xf510
{
    int player_no = (int)vals[1];
    if (((bool (*)(int *))0x9de378)(&player_no))
        set_param(local_variables,
                  (long long)*(short *)((char *)&multiplayer_data.players[0] + vals[1] * 0x103c8 + 0xf510));
    break;
}

case 433: // set_param player field at 0xf512
{
    int player_no = (int)vals[1];
    if (((bool (*)(int *))0x9de378)(&player_no))
        set_param(local_variables,
                  (long long)*(short *)((char *)&multiplayer_data.players[0] + vals[1] * 0x103c8 + 0xf512));
    break;
}

case 435: // set_param player field at 0xf514
{
    int player_no = (int)vals[1];
    if (((bool (*)(int *))0x9de378)(&player_no))
        set_param(local_variables,
                  (long long)*(short *)((char *)&multiplayer_data.players[0] + vals[1] * 0x103c8 + 0xf514));
    break;
}

case 437: // set_param player's ping
{
    int player_no = (int)vals[1];
    if (((bool (*)(const int *))0x9de378)(&player_no))
        set_param(local_variables, (long long)multiplayer_data.players[vals[1]].ping);
    break;
}

case 439: // set_param player's byte field at 0xf3a0
{
    int player_no = (int)vals[1];
    if (((bool (*)(const int *))0x9de378)(&player_no))
        set_param(local_variables,
                  (long long)*(unsigned char *)((char *)&multiplayer_data.players[0] +
                                                (long long)vals[1] * 0x103c8 + 0xf3a0));
    break;
}

case 459: // save player's picked up items for next spawn
{
    int player_no = (int)vals[0];
    if (((bool (*)(const int *))0x9de378)(&player_no) &&
        (basic_game.mode == 2 || basic_game.mode == 3))
        _ZN14Network_player35save_picked_up_items_for_next_spawnEv(multiplayer_data.players + vals[0]);
    break;
}

case 351: // set selected profile's entry field at 0x9c
{
    int index = multiplayer_data.m_0;
    if (index >= 0 &&
        (unsigned long long)index <
            (unsigned long long)(((char *)multiplayer_data.m_10 - (char *)multiplayer_data.m_8) /
                                 0x118))
        *(int *)((char *)multiplayer_data.m_8 + (long long)index * 0x118 + 0x9c) = (int)vals[0];
    break;
}

case 441: // set_param player's low 24 bits of field at 0x38
{
    int player_no = (int)vals[1];
    if (((bool (*)(const int *))0x9de378)(&player_no))
        set_param(local_variables,
                  (long long)(*(unsigned long long *)((char *)&multiplayer_data.players[0] +
                                                      (long long)vals[1] * 0x103c8 + 0x38) &
                              0xffffff));
    break;
}

case 151: // troop has equipment item
{
    res = false;
    int troop_no = (int)vals[0];
    if (((bool (*)(int))0x9de0ec)(troop_no))
    {
        const Item *equip = cur_game->troop_kinds[vals[0]].f_1008;
        for (int i = 0; i < 10; i++)
            if (equip[i].item_id == vals[1])
                res = true;
    }
    break;
}

case 132: // party_is_active
{
    unsigned int party_no = (unsigned int)vals[0];
    if (party_no >= (unsigned int)cur_game->parties.end_id)
    {
        res = false;
        break;
    }
    if (!game_party_is_valid(cur_game->parties, party_no))
    {
        res = false;
        break;
    }
    Party &party = cur_game->parties[party_no];
    res = ((party.flags & 0x1080100) == 0);
    break;
}

case 350: // set_param selected profile's entry field at 0x9c
{
    int index = multiplayer_data.m_0;
    if (index >= 0 &&
        (unsigned long long)index <
            (unsigned long long)(((char *)multiplayer_data.m_10 - (char *)multiplayer_data.m_8) /
                                 0x118))
        set_param(local_variables,
                  (long long)*(int *)((char *)multiplayer_data.m_8 + (long long)index * 0x118 + 0x9c));
    break;
}

case 72: // game_key_is_down
{
    if ((unsigned long long)vals[0] > 0x33)
        break;
    if (cur_game != 0 && cur_game->m_19630 != 0)
    {
        res = false;
        break;
    }
    int control = (int)vals[0];
    int primary = game_keys.keys[control][0];
    int secondary = game_keys.keys[control][1];
    if (primary >= 0)
        res = (rgl_keys.down[primary] != 0) ||
              (secondary >= 0 && rgl_keys.down[secondary] != 0);
    else
        res = (secondary >= 0 && rgl_keys.down[secondary] != 0);
    break;
}

case 73: // game_key_clicked
    if ((unsigned long long)vals[0] > 0x33)
        break;
    if (cur_game != 0 && cur_game->m_19630 != 0)
    {
        res = false;
        break;
    }
    if (!game_keys.clicked((int)vals[0]))
        res = false;
    break;

case 413: // set local player's selected troop
{
    if (basic_game.mode == 0)
        break;
    int slot = multiplayer_data.local_player_slot;
    if (slot < 0)
        break;
    int *field = (int *)((char *)&multiplayer_data.players[0] + (long long)slot * 0x103c8 + 0xf4e8);
    if (*field == vals[0])
        break;
    if (vals[0] != -1 && vals[0] >= (long long)*(int *)((char *)cur_game + 0x141b0))
        break;
    *field = (int)vals[0];
    break;
}

case 440: // set player's ready state flags
{
    int player_no = (int)vals[0];
    if (((bool (*)(const int *))0x9de378)(&player_no))
    {
        char value = (vals[1] != 0);
        Network_player *player =
            (Network_player *)((char *)&multiplayer_data.players[0] + vals[0] * 0x103c8);
        *(char *)((char *)player + 0xf4f8) = value;
        if (basic_game.mode != 1 && vals[2] != 0)
            *(char *)((char *)player + 0xf4f9) = value;
    }
    break;
}

case 65: // set string register from a game key's control assignment
{
    int reg_no = (int)vals[0];
    if (check_register_no(reg_no))
    {
        int control = (int)vals[1];
        if (game_keys.keys[control][0] < 0)
            basic_game.m_2cc0[reg_no] =
                language_manager.get_text(rglString("ui_no_key_assigned"));
        else
            basic_game.m_2cc0[reg_no] = rgl_keys.get_key_description(game_keys.keys[control][0]);
    }
    break;
}

case 130: // party is engaged with behavior target (behavior 8)
    if (check_party_no((int)vals[0]))
    {
        if (cur_game->parties[(unsigned int)vals[0]].behavior != 8 ||
            (long long)cur_game->parties[(unsigned int)vals[0]].behavior_target != vals[1])
            res = false;
    }
    break;

case 421: // player set agent
{
    int player_no = (int)vals[0];
    if (((bool (*)(int *))0x9de378)(&player_no))
    {
        int agent_no = (int)vals[1];
        if (((bool (*)(int *))0x9de5b2)(&agent_no))
        {
            int agent = (int)vals[1];
            int player = (int)vals[0];
            cur_mission->assign_player_to_agent(player, agent);
        }
    }
    break;
}

case 422: // player get item id
    if ((unsigned int)(basic_game.mode - 2) <= 1)
    {
        int player_no = (int)vals[1];
        if (((bool (*)(int *))0x9de378)(&player_no) && (unsigned long long)vals[2] <= 8)
            set_param(local_variables, (long long)multiplayer_data.players[vals[1]].item_ids[vals[2]]);
    }
    break;

case 460: // store value of the player's original items
{
    int player_no = (int)vals[1];
    if (((bool (*)(const int *))0x9de378)(&player_no) &&
        ((bool (*)(int *))0x9de5b2)(&multiplayer_data.players[vals[1]].agent_no) &&
        (unsigned int)(basic_game.mode - 2) <= 1)
        set_param(local_variables, (long long)multiplayer_data.players[vals[1]].get_value_of_original_items());
    break;
}

case 461: // player item slot is picked up
{
    int player_no = (int)vals[0];
    if (((bool (*)(int *))0x9de378)(&player_no) && (unsigned long long)vals[1] <= 9 &&
        (basic_game.mode == 2 || basic_game.mode == 3))
    {
        int slot = (int)vals[1];
        res = multiplayer_data.players[vals[0]].item_slot_is_picked_up(slot);
    }
    break;
}

case 465: // kick player
{
    int player_no = (int)vals[0];
    if (((bool (*)(int *))0x9de378)(&player_no) && multiplayer_data.players[vals[0]].field_f1b0 <= 2 &&
        vals[0] != 0 && (basic_game.mode == 2 || basic_game.mode == 3))
    {
        int kick_no = (int)vals[0];
        _ZN16Multiplayer_data35kick_player_later_with_notificationERKi(&multiplayer_data, kick_no);
    }
    break;
}
