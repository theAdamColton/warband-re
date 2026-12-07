// Operation::run opcodes 900..1099 (UI, presentations & scenes).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_ui_scene.inc

case 1019: // disable something (byte @0x40f5b28)
((char *)&rgl_full_mode_activated7)[-4] = 0;
break;

case 1020: // enable something (byte @0x40f5b28)
((char *)&rgl_full_mode_activated7)[-4] = 1;
break;

case 1030: // rest for hours (vals[2] == 0: wait in place), interruptible
    cur_game->field_14454 = (int)vals[1];
    cur_game->field_14450 = 0;
    cur_game->field_14448 = (float)vals[0];
    if (vals[0] > 0)
    {
        if (vals[2] != 0)
        {
            cur_game->field_1444c = 0;
            _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)cur_game->main_party).behavior = 0;
        }
        else
        {
            cur_game->field_1444c = 1;
            _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)cur_game->main_party).behavior = 8;
        }
    }
    break;

case 1031: // rest for hours, not interruptible
    cur_game->field_14454 = (int)vals[1];
    cur_game->field_14450 = 1;
    cur_game->field_14448 = (float)vals[0];
    if (vals[0] > 0)
    {
        if (vals[2] != 0)
        {
            cur_game->field_1444c = 0;
            _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)cur_game->main_party).behavior = 0;
        }
        else
        {
            cur_game->field_1444c = 1;
            _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)cur_game->main_party).behavior = 8;
        }
    }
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

case 902: // set presentation container scale
if (cur_presentation_container != 0)
    *(float *)((char *)cur_presentation_container + 0x30) = (float)vals[0] * 0.01f;
break;

case 1025: // start presentation conversation
*(int *)((char *)cur_game + 0x141f0) = (int)vals[0];
*(int *)((char *)cur_game + 0x141ec) = 5;
*(char *)((char *)cur_game + 0x141e8) = 1;
*(int *)((char *)cur_game + 0x141f4) = (int)vals[1];
break;

case 916: // add combo button object
if (cur_presentation_container != 0)
    set_param(local_variables, ((int (*)(void *))0x1064c90)(cur_presentation_container));
break;

case 917: // add text box object
if (cur_presentation_container != 0)
    set_param(local_variables, ((int (*)(void *))0x1065510)(cur_presentation_container));
break;

case 919: // add simple text box object
if (cur_presentation_container != 0)
    set_param(local_variables,
              ((Presentation_container *)cur_presentation_container)->add_text_box_simple_object());
break;

case 1063: // add random xp to player troop
{
    vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
    int r = (int)((vc_rand_seed >> 0x10) & 0x7fff) % 15817;
    cur_game->add_xp_to_troop(cur_game->player_troop,
                              (int)(((float)r / 15817.0f + 0.5f) * (float)(int)vals[0]));
    break;
}

case 1062: // add xp to troop
{
    int troop_no = (int)vals[1];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        cur_game->add_xp_to_troop(troop_no, (int)vals[0]);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
    }
    break;
}

case 946: // overlay get position
{
    int overlay = (int)vals[1];
    if (((bool (*)(int *))0x9de402)(&overlay) && check_register_no((int)vals[0]))
    {
        const char *widget =
            (const char *)((Presentation_container *)cur_presentation_container)->m_0[(int)vals[1]];
        float x = *(const float *)(widget + 0x1a4);
        float y = *(const float *)(widget + 0x1a8);
        rglVec3 &o = basic_game.position_registers[vals[0]].o;
        o.x = x;
        o.z = 0.0f;
        o.y = y;
    }
    break;
}

case 943: // add listbox object
if (cur_presentation_container != 0)
    set_param(local_variables, ((int (*)(void *))0x1060160)(cur_presentation_container));
break;

case 948: // add combo label object
if (cur_presentation_container != 0)
    set_param(local_variables,
              ((Presentation_container *)cur_presentation_container)->add_combo_label_object());
break;

case 1006: // player agent not alive?
if (cur_mission->player_agent_no == -1)
    res = false;
else
{
    Agent &agent = cur_mission->agents[(unsigned)cur_mission->player_agent_no];
    res = *(int *)((char *)&agent + 0x34) != 1;
}
break;

case 1021: // set selected party
if (check_party_no((int)vals[0]))
{
    *(int *)((char *)cur_game + 0x744) = (int)vals[0];
    *(char *)((char *)cur_game + 0x748) = 1;
}
break;

case 990: // store average difficulty rating
{
    void update_average_difficulty_rating(Game *) __asm__(
        "_ZN4Game32update_average_difficulty_ratingEv");
    update_average_difficulty_rating(cur_game);
    set_param(local_variables, (long long)(int)cur_game->field_144b4);
    break;
}

case 901: // set current presentation
if (context == 8)
{
    long long presentation_no = (unsigned int)vals[0];
    bool valid =
        (int)presentation_no >= 0 && (int)presentation_no < *(int *)0x40f3f48;
    if (!valid)
        valid = ((bool (*)(int *))0x9de3a3)((int *)&presentation_no);
    if (valid)
        *(int *)((char *)cur_game + 0x770) = (int)vals[0];
}
break;

case 921: // set object color
{
    long long index = (unsigned int)vals[0];
    bool valid = cur_presentation_container != 0 && (int)index >= 0 &&
                 (unsigned long)(int)index <
                     (((unsigned long)((void **)cur_presentation_container)[1] -
                       (unsigned long)((void **)cur_presentation_container)[0]) /
                      8);
    if (!valid)
        valid = ((bool (*)(int *))0x9de3a3)((int *)&index);
    if (valid)
        ((Presentation_container *)cur_presentation_container)
            ->set_object_color((int)vals[0], (unsigned int)vals[1]);
    break;
}

case 922: // set object alpha
{
    long long index = (unsigned int)vals[0];
    bool valid = cur_presentation_container != 0 && (int)index >= 0 &&
                 (unsigned long)(int)index <
                     (((unsigned long)((void **)cur_presentation_container)[1] -
                       (unsigned long)((void **)cur_presentation_container)[0]) /
                      8);
    if (!valid)
        valid = ((bool (*)(int *))0x9de3a3)((int *)&index);
    if (valid)
        ((void (*)(Presentation_container *, int, unsigned int))0x1058a90)(
            (Presentation_container *)cur_presentation_container, (int)vals[0], (unsigned int)vals[1]);
    break;
}

case 923: // set object hilight color
{
    long long index = (unsigned int)vals[0];
    bool valid = cur_presentation_container != 0 && (int)index >= 0 &&
                 (unsigned long)(int)index <
                     (((unsigned long)((void **)cur_presentation_container)[1] -
                       (unsigned long)((void **)cur_presentation_container)[0]) /
                      8);
    if (!valid)
        valid = ((bool (*)(int *))0x9de3a3)((int *)&index);
    if (valid)
        ((Presentation_container *)cur_presentation_container)
            ->set_object_hilight_color((int)vals[0], (unsigned int)vals[1]);
    break;
}

case 924: // set object hilight alpha
{
    long long index = (unsigned int)vals[0];
    bool valid = cur_presentation_container != 0 && (int)index >= 0 &&
                 (unsigned long)(int)index <
                     (((unsigned long)((void **)cur_presentation_container)[1] -
                       (unsigned long)((void **)cur_presentation_container)[0]) /
                      8);
    if (!valid)
        valid = ((bool (*)(int *))0x9de3a3)((int *)&index);
    if (valid)
        ((Presentation_container *)cur_presentation_container)
            ->set_object_hilight_alpha((int)vals[0], (unsigned int)vals[1]);
    break;
}

case 1095: // set troop field 0x1004
{
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < *(int *)((char *)cur_game + 0x141b0))
        *(char *)(*(long *)((char *)cur_game + 0x141a8) + vals[0] * 0x1070 + 0x1004) =
            (vals[1] != 0);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Troop ID: %d", current_opcode,
                     troop_no);
        report_script_error(buf);
    }
    break;
}

case 1005: // number of active teams at most?
{
    int count = 0;
    for (int i = 0; i < 8; i++)
        if (*(int *)((char *)cur_mission + 0xcc7c + i * 0x18) > 0)
            count++;
    res = ((long long)count <= vals[0]);
    break;
}

case 914: // add slider object
if (cur_presentation_container != 0)
    set_param(local_variables, ((Presentation_container *)cur_presentation_container)
                                   ->add_slider_object((int)vals[1], (int)vals[2]));
break;

case 915: // add fill slider object
if (cur_presentation_container != 0)
    set_param(local_variables, ((Presentation_container *)cur_presentation_container)
                                   ->add_fill_slider_object((int)vals[1], (int)vals[2]));
break;

case 942: // add number box object
if (cur_presentation_container != 0)
    set_param(local_variables, ((Presentation_container *)cur_presentation_container)
                                   ->add_number_box_object((int)vals[1], (int)vals[2]));
break;

case 927: // set object value
{
    long long index = (unsigned int)vals[0];
    bool valid = cur_presentation_container != 0 && (int)index >= 0 &&
                 (unsigned long)(int)index <
                     (((unsigned long)((void **)cur_presentation_container)[1] -
                       (unsigned long)((void **)cur_presentation_container)[0]) /
                      8);
    if (!valid)
        valid = ((bool (*)(int *))0x9de3a3)((int *)&index);
    if (valid)
        ((Presentation_container *)cur_presentation_container)
            ->set_object_value((int)vals[0], (int)vals[1]);
    break;
}

case 928: // set object boundaries
{
    long long index = (unsigned int)vals[0];
    bool valid = cur_presentation_container != 0 && (int)index >= 0 &&
                 (unsigned long)(int)index <
                     (((unsigned long)((void **)cur_presentation_container)[1] -
                       (unsigned long)((void **)cur_presentation_container)[0]) /
                      8);
    if (!valid)
        valid = ((bool (*)(int *))0x9de3a3)((int *)&index);
    if (valid)
        ((Presentation_container *)cur_presentation_container)
            ->set_object_boundaries((int)vals[0], (int)vals[1], (int)vals[2]);
    break;
}

case 1096: // set faction field 0xd44
{
    int faction_no = (int)vals[0];
    if (faction_no >= 0 && faction_no < *(int *)((char *)cur_game + 0x14200))
        *(char *)(cur_game->field_141f8 + vals[0] * 0xd48 + 0xd44) = (vals[1] != 0);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Faction ID: %d", current_opcode,
                     faction_no);
        report_script_error(buf);
    }
    break;
}

case 1098: // set quest field 0xd64
{
    int quest_no = (int)vals[0];
    if (quest_no >= 0 && quest_no < *(int *)((char *)cur_game + 0x14220))
        *(char *)((char *)cur_game->quests + vals[0] * 0xda0 + 0xd64) = (vals[1] != 0);
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Quest ID: %d", current_opcode,
                     quest_no);
        report_script_error(buf);
    }
    break;
}

case 1097: // set party field 0x5df4
if (check_party_no((int)vals[0]))
{
    Party &party = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]);
    *(char *)((char *)&party + 0x5df4) = (vals[1] != 0);
}
break;

case 911: // add mesh object
{
    int mesh_id = (int)vals[1];
    if (cur_presentation_container != 0 && mesh_id >= 0 && mesh_id < *(int *)0x215b308)
        set_param(local_variables,
                  ((Presentation_container *)cur_presentation_container)->add_mesh_object(mesh_id));
    else if (cur_presentation_container != 0)
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Mesh ID: %d", current_opcode,
                     mesh_id);
        report_script_error(buf);
    }
    break;
}

case 918: // create image button overlay (toggle style: widget field 0x31c = 1)
    if (cur_presentation_container != 0 && ((bool (*)(int))0x9dddce)((int)vals[1]) &&
        ((bool (*)(int))0x9dddce)((int)vals[2]))
    {
        Presentation_container *pc = (Presentation_container *)cur_presentation_container;
        int index = pc->add_image_button_object((int)vals[1], (int)vals[2]);
        *(int *)((char *)pc->m_0[index] + 0x31c) = 1;
        set_param(local_variables, (long long)index);
    }
    break;

case 938: // create image button overlay with tableau material
    if (cur_presentation_container != 0 &&
        (vals[1] == -1 || ((bool (*)(int))0x9dddce)((int)vals[1])) &&
        ((bool (*)(int))0x9de4c2)((int)vals[2]))
        set_param(local_variables, (long long)((Presentation_container *)cur_presentation_container)
                                       ->add_image_button_object_with_tableau_material((int)vals[1], (int)vals[2], (int)vals[3]));
    break;

case 939: // create mesh overlay with tableau material
    if (cur_presentation_container != 0 &&
        (vals[1] == -1 || ((bool (*)(int))0x9dddce)((int)vals[1])) &&
        ((bool (*)(int))0x9de4c2)((int)vals[2]))
        set_param(local_variables, (long long)((Presentation_container *)cur_presentation_container)
                                       ->add_mesh_object_with_tableau_material((int)vals[1], (int)vals[2], (int)vals[3]));
    break;

case 900: // queue presentation window change
{
    int presentation_no = (int)vals[0];
    if (presentation_no >= 0 && presentation_no < *(int *)0x40f3f48)
    {
        Window_change_info info = {15, presentation_no};
        _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_(
            (char *)cur_game + 0x818, &info);
    }
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Presentation ID: %d",
                     current_opcode, presentation_no);
        report_script_error(buf);
    }
    break;
}

case 930: // set object mesh rotation
{
    int index = (int)vals[0];
    bool valid =
        cur_presentation_container != 0 && index >= 0 &&
        (unsigned long)index < (((unsigned long)((void **)cur_presentation_container)[1] -
                                 (unsigned long)((void **)cur_presentation_container)[0]) /
                                8);
    if (!valid)
        valid = ((bool (*)(int *))0x9de3a3)(&index);
    if (valid)
        ((void (*)(void *, int, rglMat3 const &))0x1057ce0)(
            cur_presentation_container, (int)vals[0],
            *(rglMat3 const *)(0x40f6820 + (vals[1] << 6)));
    break;
}

case 949: // object obtain focus
{
    int index = (int)vals[0];
    bool valid =
        cur_presentation_container != 0 && index >= 0 &&
        (unsigned long)index < (((unsigned long)((void **)cur_presentation_container)[1] -
                                 (unsigned long)((void **)cur_presentation_container)[0]) /
                                8);
    if (!valid)
        valid = ((bool (*)(int *))0x9de3a3)(&index);
    if (valid)
        ((Presentation_container *)cur_presentation_container)->object_obtain_focus(index);
    break;
}

case 944: // add mesh object with item id
{
    int item_no = (int)vals[1];
    if (cur_presentation_container == 0)
        break;
    if (item_no >= 0 && item_no < num_item_kinds)
        set_param(local_variables,
                  ((int (*)(void *, int))0x1079900)(cur_presentation_container, item_no));
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    break;
}

case 985: // autosave notice
{
    rglString text("ui_autosaving");
    post_message_to_screen(language_manager.get_text(text), -1);
}
save_current_game(-1, 0);
break;

case 1090: // set info page tableau
{
    int info_page = (int)vals[0];
    if (info_page < 0 || info_page >= *(int *)((char *)cur_game + 0x14230))
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Info_page ID: %d",
                     current_opcode, info_page);
        report_script_error(buf);
        break;
    }
    int tableau = (int)vals[1];
    long long diff = *(long long *)0x40f3ee8 - *(long long *)0x40f3ee0;
    unsigned long count = (unsigned long)(diff >> 3) * 0x7d6343eb1a1f58d1ULL;
    if (tableau < 0 || (unsigned long)tableau >= count)
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Tableau ID: %d",
                     current_opcode, tableau);
        report_script_error(buf);
        break;
    }
    *(int *)(*(char **)((char *)cur_game + 0x14228) + vals[0] * 0xb90 + 0xb88) = (int)vals[1];
    break;
}

case 925: // set object size
{
    int index = (int)vals[0];
    bool valid = cur_presentation_container != 0 && index >= 0 &&
                 (unsigned long)index <
                     (((unsigned long)((char **)cur_presentation_container)[1] -
                       (unsigned long)((char **)cur_presentation_container)[0]) /
                      8);
    if (!valid)
        valid = ((bool (*)(int *))0x9de3a3)(&index);
    if (valid && check_register_no((int)vals[1]))
        ((void (*)(void *, int, rglVec2 const &))0x1068950)(
            cur_presentation_container, (int)vals[0],
            *(rglVec2 const *)(0x40f6850 + (vals[1] << 6)));
    break;
}

case 926: // set object position
{
    int index = (int)vals[0];
    bool valid = cur_presentation_container != 0 && index >= 0 &&
                 (unsigned long)index <
                     (((unsigned long)((char **)cur_presentation_container)[1] -
                       (unsigned long)((char **)cur_presentation_container)[0]) /
                      8);
    if (!valid)
        valid = ((bool (*)(int *))0x9de3a3)(&index);
    if (valid && check_register_no((int)vals[1]))
        ((Presentation_container *)cur_presentation_container)
            ->set_object_position((int)vals[0], *(rglVec2 const *)(0x40f6850 + (vals[1] << 6)));
    break;
}

case 947: // hide or unhide object by operand 1
{
    int index = (int)vals[0];
    bool valid = cur_presentation_container != 0 && index >= 0 &&
                 (unsigned long)index <
                     (((unsigned long)((char **)cur_presentation_container)[1] -
                       (unsigned long)((char **)cur_presentation_container)[0]) /
                      8);
    if (!valid)
        valid = ((bool (*)(int *))0x9de3a3)(&index);
    if (valid)
    {
        rglWidget_base *widget =
            ((Presentation_container *)cur_presentation_container)->m_0[(int)vals[0]];
        if ((int)vals[1] == 0)
            widget->hide();
        else
            widget->unhide();
    }
    break;
}

case 1070: // clear top byte of selected party flags
if (check_party_no((int)vals[0]))
{
    _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]);
    Party &party = _ZN14rglHash_vectorI5PartyEixEj(&cur_game->parties, (unsigned int)vals[0]);
    *(unsigned long long *)((char *)&party + 0x258) &= 0x00ffffffffffffffULL;
}
break;

case 913: // add image button object
{
    if (cur_presentation_container == 0)
        break;
    int mesh_id = (int)vals[0];
    int highlight_mesh_id = (int)vals[1];
    bool valid = mesh_id >= 0 && mesh_id < *(int *)0x215b308;
    if (valid)
        valid = highlight_mesh_id >= 0 && highlight_mesh_id < *(int *)0x215b308;
    if (!valid)
    {
        int bad = (mesh_id < 0 || mesh_id >= *(int *)0x215b308) ? mesh_id : highlight_mesh_id;
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Mesh ID: %d", current_opcode,
                     bad);
        report_script_error(buf);
        break;
    }
    set_param(local_variables, ((Presentation_container *)cur_presentation_container)
                                   ->add_image_button_object(mesh_id, highlight_mesh_id));
    break;
}

case 1080: // set party size range
{
    long long min = vals[0];
    long long max = vals[1];
    if (min < 0)
        min = 0;
    else if (min > 0x65)
        min = 0x65;
    if (max < 0)
        max = 0;
    else if (max > 0x65)
        max = 0x65;
    if (min <= max)
    {
        cur_game->field_14458 = (int)min;
        cur_game->field_1445c = (int)max;
    }
    break;
}

case 951: // set object container overlay
{
    int index = (int)vals[0];
    bool valid = cur_presentation_container != 0 && index >= 0 &&
                 (unsigned long)index <
                     (((unsigned long)((char **)cur_presentation_container)[1] -
                       (unsigned long)((char **)cur_presentation_container)[0]) /
                      8);
    if (!valid)
        valid = ((bool (*)(int *))0x9de3a3)(&index);
    if (!valid)
        break;
    int overlay = (int)vals[1];
    if (overlay != -1)
    {
        bool overlay_valid = cur_presentation_container != 0 && overlay >= 0 &&
                             (unsigned long)overlay <
                                 (((unsigned long)((char **)cur_presentation_container)[1] -
                                   (unsigned long)((char **)cur_presentation_container)[0]) /
                                  8);
        if (!overlay_valid)
            overlay_valid = ((bool (*)(int *))0x9de3a3)(&overlay);
        if (!overlay_valid)
            break;
    }
    ((void (*)(void *, int const &, int const &))0x1058500)(cur_presentation_container, index,
                                                            overlay);
    break;
}

case 991: // store rounded level experience threshold
{
    unsigned long long index = (unsigned long long)vals[0];
    if (index > 0x3f)
        break;
    float value = (float)*(int *)(0x143c1e0 + index * 4) * *(float *)0x448fa44;
    float floored = floorf(value);
    float frac = value - floored;
    int result = (int)floored + !(frac <= 0.5f);
    set_param(local_variables, result);
    break;
}

case 903: // presentation object exists?
{
    int presentation_no = (int)vals[0];
    if (presentation_no < 0 || presentation_no >= *(int *)0x40f3f48)
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Presentation ID: %d",
                     current_opcode, presentation_no);
        report_script_error(buf);
        break;
    }
    long long wanted = vals[0];
    if (game_screen.active_windows().back() == 10)
    {
        char *window = (char *)game_screen.window(10);
        rglWidget_base **begin = *(rglWidget_base ***)(window + 0x158);
        rglWidget_base **end = *(rglWidget_base ***)(window + 0x160);
        bool found = false;
        for (rglWidget_base **p = begin; p != end; ++p)
        {
            if ((long long)*(int *)((char *)*p + 0x18) == wanted)
            {
                found = true;
                break;
            }
        }
        res = found;
    }
    else if (cur_presentation_container != 0)
        res = (long long)*(int *)((char *)cur_presentation_container + 0x18) == wanted;
    else
        res = false;
    break;
}
