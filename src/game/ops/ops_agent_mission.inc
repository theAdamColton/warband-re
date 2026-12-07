// Operation::run opcodes 1700..1999 (agents & missions).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_agent_mission.inc

case 1906: // mission field_d778 = value
    *(int *)((char *)cur_mission + 0xd778) = (int)vals[0];
    break;

case 1935: // reset mission timing flags
    *(char *)((char *)cur_game + 0x14484) = 1;
    *(char *)((char *)cur_game + 0x14485) = 0;
    break;

case 1936: // toggle mission timing flags
    *(char *)((char *)cur_game + 0x14485) = 1;
    *(char *)((char *)cur_game + 0x14484) = 0;
    break;

case 1930: // add reinforcements
    _ZN7Mission18add_reinforcementsEii(cur_mission, (int)vals[0], (int)vals[1]);
    break;

case 1920: // set agent id of troop
    *(int *)((char *)cur_mission + 0xd8e8) = cur_mission->get_agent_id_of_troop((int)vals[0]);
    break;

case 1912: // set game field_14470
    if ((unsigned long long)vals[0] <= 0x7f)
        *(int *)((char *)cur_game + 0x14470) = (int)vals[0];
    break;

case 1984: // mark tableau manager dirty when scenes exist
{
    long long diff = (long long)*(void ***)0x40f3f00 - (long long)*(void ***)0x40f3ef8;
    if ((diff >> 3) != 0)
        *(int *)0x40f3f10 = 1;
    break;
}

case 1910: // set current scene id after validation
{
    int scene_no = (int)vals[0];
    if (scene_no >= 0 && scene_no < *(int *)((char *)cur_game + 0x14210))
        *(int *)((char *)cur_game + 0x1446c) = scene_no;
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Scene ID: %d", current_opcode,
                     scene_no);
        report_script_error(buf);
    }
    break;
}

case 1700: // get player agent number
    if (cur_mission != 0)
        set_param(local_variables, (long long)cur_mission->player_agent_no);
    break;

case 1782: // entry point active?
    if ((unsigned long long)vals[0] <= 0x7f && cur_mission != 0)
        res = *(char *)((char *)cur_mission + (long long)vals[0] * 0x138 + 0xbf8) != 0;
    break;

case 1985: // set current tableau scene field_550
{
    char *begin = *(char **)0x40f3ef8;
    char *end = *(char **)0x40f3f00;
    long long count = (end - begin) >> 3;
    if (count != 0)
        *(int *)(*(void **)(begin + (count - 1) * 8) + 0x550) = (int)vals[0];
    break;
}

case 1987: // set current tableau scene vector at field_554 (fixed point)
{
    char *begin = *(char **)0x40f3ef8;
    char *end = *(char **)0x40f3f00;
    long long count = (end - begin) >> 3;
    if (count != 0)
    {
        char *scene = *(char **)(begin + (count - 1) * 8);
        float fpm = (float)basic_game.fixed_point_multiplier;
        *(float *)(scene + 0x55c) = (float)vals[2] / fpm;
        *(float *)(scene + 0x558) = (float)vals[1] / fpm;
        *(float *)(scene + 0x554) = (float)vals[0] / fpm;
    }
    break;
}

case 1997: // set current tableau scene field_3f8
{
    char *begin = *(char **)0x40f3ef8;
    char *end = *(char **)0x40f3f00;
    long long count = (end - begin) >> 3;
    if (count != 0)
        *(int *)(*(void **)(begin + (count - 1) * 8) + 0x3f8) = (int)vals[0];
    break;
}

case 1998: // clear current tableau scene field_3fc
{
    char *begin = *(char **)0x40f3ef8;
    char *end = *(char **)0x40f3f00;
    long long count = (end - begin) >> 3;
    if (count != 0)
        *(int *)(*(void **)(begin + (count - 1) * 8) + 0x3fc) = 0;
    break;
}

case 1723: // store agent field 0x92b4 (0x92b8 when vals[2] is set)
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
    {
        Agent &agent = cur_mission->agents[(unsigned int)vals[1]];
        if (vals[2] != 0)
            set_param(local_variables, (long long)agent.field_92b8);
        else
            set_param(local_variables, (long long)agent.field_92b4);
    }
    break;
}

case 1853: // store scene prop kind of a prop instance (fails when unset)
{
    int object_no = (int)vals[1];
    if (((bool (*)(int *))0x9de64d)(&object_no))
    {
        int kind = cur_mission->mission_objects[(unsigned int)vals[1]].sub_kind_no;
        if (kind >= 0)
            set_param(local_variables, (long long)kind);
        else
            res = false;
    }
    break;
}

case 1701: // get game field 0x758 (0x760 when operand 1 is set)
    set_param(local_variables,
              (long long) * (int *)((char *)cur_game + (vals[1] != 0 ? 0x760 : 0x758)));
    break;

case 1705: // get game field 0x75c (0x764 when operand 1 is set)
    set_param(local_variables,
              (long long) * (int *)((char *)cur_game + (vals[1] != 0 ? 0x764 : 0x75c)));
    break;

case 1712: // agent slot is in use?
{
    int agent_no = (int)vals[0];
    res = false;
    if (agent_no >= 0 && agent_no < cur_mission->agents.num_allocated)
        res = cur_mission->agents[agent_no].valid != 0;
    break;
}

case 1788: // team relation is negative?
    if ((unsigned long long)vals[0] <= 7 && (unsigned long long)vals[1] <= 7)
        res = cur_mission->team_relations[vals[0]][vals[1]] < 0;
    break;

case 1810: // count scene prop instances
{
    int kind_no = (int)vals[1];
    if (kind_no < 0 || num_mob_kinds <= kind_no)
    {
        char msg[0x200];
        rgl_snprintf(msg, sizeof msg, "SCRIPT WARNING ON OPCODE %d: Invalid Scene_prop ID: %d",
                     current_opcode, kind_no);
        char buf[0x400];
        rgl_snprintf(buf, sizeof buf, "%s; LINE NO: %d:", msg, current_operation_no);
        post_message_to_screen(rglString(buf), *(const int *)0x143c184);
        rgl_log.m_b.append(rglString(buf));
        rgl_log.m_b.append(rglString(" "));
        if (rgl_log.m_auto_flush)
        {
            if (rgl_log.discard)
                rgl_log.m_b.clear();
            else if (rgl_log.open && rgl_log.m_flushed_length < rgl_log.m_b.length)
            {
                fwrite(rgl_log.m_b.char_p() + rgl_log.m_flushed_length, 1,
                       rgl_log.m_b.length - rgl_log.m_flushed_length, rgl_log.m_file);
                rgl_log.m_flushed_length = rgl_log.m_b.length;
                fflush(rgl_log.m_file);
            }
        }
        _ZN17rglIO_text_streamlsEPKc(&rgl_log, "\n");
        num_script_errors = 1;
    }
    else
        set_param(local_variables, (long long)cur_mission->get_num_instances_of_scene_prop(kind_no));
    break;
}

case 1830: // get number of scene item instances
{
    int kind_no = (int)vals[1];
    if (kind_no >= 0 && kind_no < num_item_kinds)
        set_param(local_variables, (long long)cur_mission->get_num_instances_of_scene_item(kind_no));
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     kind_no);
        report_script_error(buf);
    }
    break;
}

case 1832: // get number of scene spawned item instances
{
    int kind_no = (int)vals[1];
    if (kind_no >= 0 && kind_no < num_item_kinds)
        set_param(local_variables, (long long)cur_mission->get_num_instances_of_scene_spawned_item(kind_no));
    else
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     kind_no);
        report_script_error(buf);
    }
    break;
}

case 1970: // set spawn position from position register
    if (check_register_no((int)vals[0]))
        cur_game->spawn_frame = basic_game.position_registers[vals[0]];
    break;

case 1972: // spawn agent
{
    basic_game.registers[0] = -1;
    int troop_no = (int)vals[0];
    if (troop_no >= 0 && troop_no < cur_game->field_141b0)
    {
        int group_no = 0;
        int face = (unsigned int)cur_game->troop_kinds[troop_no].flags & 0xf;
        int item_ids[10];
        int *item = item_ids;
        int *item_end = item_ids + 10;
        while (item != item_end)
            *item++ = -1;
        vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
        basic_game.registers[0] =
            cur_mission->add_agent(cur_game->spawn_frame, -1, troop_no, -1, -1, 0, group_no,
                                   (vc_rand_seed >> 0x10) & 0x7fff, face, 0, 0, 0, item_ids, -1, -1);
    }
    break;
}

case 1907: // finish mission (start the mission clock)
{
    int v = (int)vals[0];
    int clock_index = *(int *)((char *)cur_mission + 0xcd80);
    int delta = (int)((float)-v * 100000.0f);
    *(char *)((char *)cur_mission + 0xcd90) = 1;
    *(long long *)((char *)cur_mission + 0xcd88) = (long long)rgl_cur_msec[clock_index] - delta;
    break;
}

case 1834: // current scene flag 0x800 is clear
{
    int scene_no = cur_mission->scene_no;
    if (scene_no >= 0 && scene_no < *(int *)((char *)cur_game + 0x14210))
        res = (cur_game->sites[scene_no].flags & 0x800) == 0;
    break;
}

case 1999: // cur_tableau_add_override_item
{
    char *begin = *(char **)0x40f3ef8;
    char *end = *(char **)0x40f3f00;
    long long count = (end - begin) >> 3;
    if (count != 0)
    {
        char *scene = *(char **)(begin + (count - 1) * 8);
        int index = *(int *)(scene + 0x3fc);
        *(int *)(scene + index * 4 + 0x400) = (int)vals[0];
        *(int *)(scene + 0x3fc) = index + 1;
    }
    break;
}

case 1831: // id of the given instance of a scene item kind
{
    int item_no = (int)vals[1];
    if (item_no < 0 || item_no >= num_item_kinds)
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    else
    {
        int instance = cur_mission->get_instance_of_scene_item(item_no, (int)vals[2]);
        if (instance >= 0)
            set_param(local_variables, (long long)instance);
        else
            res = false;
    }
    break;
}


case 1887: // prop instance entity: call its vtable slot 0xf8
{
    int object_no = (int)vals[0];
    if (((bool (*)(int *))0x9de64d)(&object_no))
    {
        rglEntity *entity = cur_mission->mission_objects[(unsigned int)vals[0]].entity;
        // Slot 0xf8 lies past the rglEntity vtable; the dynamic class is not yet identified.
        if (entity != 0)
            (*(void (**)(rglEntity *))(*(char **)entity + 0xf8))(entity);
    }
    break;
}

case 1891: // replace scene items with scene props
{
    int item_no = (int)vals[0];
    int prop_no = (int)vals[1];
    if (item_no < 0 || item_no >= num_item_kinds)
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    else if (prop_no < 0 || prop_no >= num_mob_kinds)
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Scene_prop ID: %d", current_opcode,
                     prop_no);
        report_script_error(buf);
    }
    else if ((unsigned int)(context + 0x14) <= 1)
        cur_mission->replace_scene_items_with_scene_props((int)vals[0], (int)vals[1]);
    break;
}


case 1833: // id of the given instance of a scene spawned item kind
{
    int item_no = (int)vals[1];
    if (item_no < 0 || item_no >= num_item_kinds)
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT ERROR ON OPCODE %d: Invalid Item Kind ID: %d", current_opcode,
                     item_no);
        report_script_error(buf);
    }
    else
    {
        int instance = cur_mission->get_instance_of_scene_spawned_item(item_no, (int)vals[2]);
        if (instance >= 0)
            set_param(local_variables, (long long)instance);
        else
            res = false;
    }
    break;
}

case 1811: // id of the given instance of a scene prop kind
{
    int prop_no = (int)vals[1];
    if (prop_no < 0 || prop_no >= num_mob_kinds)
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Scene_prop ID: %d", current_opcode,
                     prop_no);
        report_script_error(buf);
    }
    else
    {
        int instance = cur_mission->get_instance_of_scene_prop(prop_no, (int)vals[2]);
        if (instance >= 0)
            set_param(local_variables, (long long)instance);
        else
            res = false;
    }
    break;
}

case 1838: // mission object slot is in use?
    res = cur_mission != 0 && cur_mission->mission_objects.is_valid((int)vals[0]);
    break;

case 1890: // replace scene props
{
    int prop_no = (int)vals[0];
    int new_prop_no = (int)vals[1];
    if (prop_no < 0 || prop_no >= num_mob_kinds)
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Scene_prop ID: %d", current_opcode,
                     prop_no);
        report_script_error(buf);
    }
    else if (new_prop_no < 0 || new_prop_no >= num_mob_kinds)
    {
        char buf[512];
        rgl_snprintf(buf, sizeof buf, "SCRIPT WARNING ON OPCODE %d: Invalid Scene_prop ID: %d", current_opcode,
                     new_prop_no);
        report_script_error(buf);
    }
    else if ((unsigned int)(context + 0x14) <= 1)
        cur_mission->replace_scene_props(prop_no, new_prop_no);
    break;
}

case 1950: // set current color (0.01 scale)
    *(float *)((char *)cur_game + 0x16448) = (float)vals[2] * 0.01f;
    *(float *)((char *)cur_game + 0x16444) = (float)vals[1] * 0.01f;
    *(float *)((char *)cur_game + 0x16440) = (float)vals[0] * 0.01f;
    break;

case 1955: // set position delta (0.01 scale)
    *(float *)((char *)cur_game + 0x16458) = (float)vals[2] * 0.01f;
    *(float *)((char *)cur_game + 0x16454) = (float)vals[1] * 0.01f;
    *(float *)((char *)cur_game + 0x16450) = (float)vals[0] * 0.01f;
    break;

case 1805: // clear the path of every AI agent whose mesh face gets flagged
{
    if (cur_mission != 0)
    {
        bool flag = vals[1] != 0;
        for (rglAI_mesh_face *face = cur_mission->ai_mesh.face_head(); face != 0; face = face->next)
        {
            if (face->f_a0 == vals[0])
                face->f_a4 = flag;
        }
        rglStable_vector<Agent> &agents = cur_mission->agents;
        for (int id = agents.first(); id < agents.num; agents.next(id))
        {
            Agent &agent = agents[id];
            if (*(int *)((char *)&agent + 0x2a8) == 1)
            {
                *(int *)((char *)&agent + 0x8b58) = 0;
                *(int *)((char *)&agent + 0xa78) = 1;
            }
        }
    }
    break;
}

case 1702: // agent is alive?
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        res = *(int *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x34) == 1;
    break;
}

case 1703: // agent has knocked-down status?
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        res = *(int *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x34) == 4;
    break;
}

case 1707: // agent field_2a8 is set
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        res = *(int *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x2a8) == 1;
    break;
}

case 1725: // set agent field_92b1
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        *(bool *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x92b1) = vals[1] != 0;
    break;
}

case 1733: // set agent field_92b0
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        *(bool *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x92b0) = vals[1] != 0;
    break;
}

case 1735: // clear agent field_904c
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        *(int *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x904c) = 0;
    break;
}

case 1737: // agent field_9054 = value
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        *(int *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x9054) = (int)vals[1];
    break;
}

case 1741: // agent field_12c = value
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        *(int *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x12c) = (int)vals[1];
    break;
}

case 1742: // agent field_130 = value
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        *(int *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x130) = (int)vals[1];
    break;
}

case 1757: // agent field_9438 = value
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        *(int *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x9438) = (int)vals[1];
    break;
}

case 1762: // agent field_929c = value != 0
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        *(bool *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x929c) = vals[1] != 0;
    break;
}

case 1766: // agent field_984 = value
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        *(int *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x984) = (int)vals[1];
    break;
}
case 1728: // agent refill ammo
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        cur_mission->agents[(unsigned int)vals[0]].refill_ammo((int)vals[1]);
    break;
}

case 1754: // set agent field_90e0
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        *(bool *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x90e0) = vals[1] != 0;
    break;
}

case 1758: // set agent attach offset x
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        cur_mission->agents[(unsigned int)vals[0]].attach_offset_x = (float)vals[1];
    break;
}

case 1759: // set agent attach offset z
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        cur_mission->agents[(unsigned int)vals[0]].attach_offset_z = (float)vals[1];
    break;
}

case 1812: // scene prop instance entity flag 0x170 is set
{
    int object_no = (int)vals[1];
    if (((bool (*)(int *))0x9de64d)(&object_no))
    {
        const char *entity = (const char *)cur_mission->mission_objects[(unsigned int)vals[1]].entity;
        if (entity[0x170] != 0)
            set_param(local_variables, 1);
        else
            set_param(local_variables, 0);
    }
    break;
}

case 1814: // set mission object size
{
    int object_no = (int)vals[0];
    if (((bool (*)(int *))0x9de64d)(&object_no))
    {
        Mission_object &obj = cur_mission->mission_objects[(unsigned int)vals[0]];
        float size = (float)vals[1];
        obj.m_274 = size;
        obj.m_270 = size;
    }
    break;
}

case 1815: // get mission object size in use
{
    int object_no = (int)vals[1];
    if (((bool (*)(int *))0x9de64d)(&object_no))
        set_param(local_variables, (long long)cur_mission->mission_objects[(unsigned int)vals[1]].m_274);
    break;
}

case 1816: // get mission object requested size
{
    int object_no = (int)vals[1];
    if (((bool (*)(int *))0x9de64d)(&object_no))
        set_param(local_variables, (long long)cur_mission->mission_objects[(unsigned int)vals[1]].m_270);
    break;
}

case 1817: // get mission object field_278
{
    int object_no = (int)vals[1];
    if (((bool (*)(int *))0x9de64d)(&object_no))
        set_param(local_variables, (long long)cur_mission->mission_objects[(unsigned int)vals[1]].m_278);
    break;
}

case 1840: // get mission object field_258
{
    int object_no = (int)vals[1];
    if (((bool (*)(int *))0x9de64d)(&object_no))
        set_param(local_variables, (long long)cur_mission->mission_objects[(unsigned int)vals[1]].m_258);
    break;
}

case 1841: // get mission object field_25c
{
    int object_no = (int)vals[1];
    if (((bool (*)(int *))0x9de64d)(&object_no))
        set_param(local_variables, (long long)cur_mission->mission_objects[(unsigned int)vals[1]].m_25c);
    break;
}

case 1828: // store team gap distance for group class
{
    int team_no = (int)vals[1];
    if (((bool (*)(int *))0x9dda65)(&team_no))
    {
        int group_class = (int)vals[2];
        int team = (int)vals[1];
        set_param(local_variables, (long long)cur_mission->get_gap_distance_from_group_class(team, group_class));
    }
    break;
}

case 1981: // set scene prop meta mesh tableau material
    if (((bool (*)(int))0x9de4c2)((int)vals[0]) && context == -50)
    {
        rglMeta_mesh *meta_mesh = ((rglMeta_mesh * (*)(int))0x9dd5ca)(-50);
        if (meta_mesh)
        {
            int key = (int)vals[1];
            int tableau_no = (int)vals[0];
            _ZN12rglMeta_mesh12set_materialEP11rglMaterial(meta_mesh,
                                                           tableau_manager.get_tableau_material(tableau_no, key));
        }
        else
        {
            rglMesh *mesh = ((rglMesh * (*)(int))0x9dd649)(-50);
            if (mesh)
            {
                int key = (int)vals[1];
                int tableau_no = (int)vals[0];
                mesh->set_material(tableau_manager.get_tableau_material(tableau_no, key));
            }
        }
    }
    break;

case 1982: // set prop mesh tableau material
    if (((bool (*)(int))0x9de4c2)((int)vals[0]) && context == -40)
    {
        rglMesh *mesh = ((rglMesh * (*)(int))0x9dd649)(-40);
        if (mesh)
        {
            int key = (int)vals[1];
            int tableau_no = (int)vals[0];
            mesh->set_material(tableau_manager.get_tableau_material(tableau_no, key));
        }
        else
        {
            rglMeta_mesh *meta_mesh = ((rglMeta_mesh * (*)(int))0x9dd5ca)(-40);
            if (meta_mesh)
            {
                int key = (int)vals[1];
                int tableau_no = (int)vals[0];
                _ZN12rglMeta_mesh12set_materialEP11rglMaterial(meta_mesh,
                                                               tableau_manager.get_tableau_material(tableau_no, key));
            }
        }
    }
    break;

case 1983: // set mesh tableau material
    if (((bool (*)(int))0x9de4c2)((int)vals[0]) && context == -70)
    {
        rglMesh *mesh = ((rglMesh * (*)(int))0x9dd649)(-70);
        if (mesh)
        {
            int key = (int)vals[1];
            int tableau_no = (int)vals[0];
            mesh->set_material(tableau_manager.get_tableau_material(tableau_no, key));
        }
    }
    break;

case 1734: // set agent field_a34 (percent)
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no) && vals[1] >= 0)
        cur_mission->agents[(unsigned int)vals[0]].field_a34 = (float)vals[1] * 0.01f;
    break;
}

case 1801: // scene prop has agent on it
{
    int object_no = (int)vals[0];
    if (((bool (*)(int *))0x9de64d)(&object_no))
    {
        int agent_no = (int)vals[1];
        if (((bool (*)(int *))0x9de5b2)(&agent_no))
        {
            int agent = (int)vals[1];
            int object = (int)vals[0];
            res = cur_mission->check_scene_prop_instance_has_agent_on_it(object, agent);
        }
    }
    break;
}

case 1820: // set mission object size in use, growing the requested size
{
    int object_no = (int)vals[0];
    if (((bool (*)(int *))0x9de64d)(&object_no))
    {
        Mission_object &obj = cur_mission->mission_objects[(unsigned int)vals[0]];
        float size = (float)vals[1];
        obj.m_274 = size;
        if (size > obj.m_270)
            obj.m_270 = size;
    }
    break;
}

case 1866: // stop mission object animation
{
    int object_no = (int)vals[0];
    if (((bool (*)(int *))0x9de64d)(&object_no) && cur_mission != 0)
    {
        Mission_object &obj = cur_mission->mission_objects[(unsigned int)vals[0]];
        obj.m_198 = 0;
        obj.m_190 = 0;
        obj.m_19c = 0;
    }
    break;
}

case 1743: // set agent animation progress (fixed point)
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
    {
        Agent &agent = cur_mission->agents[(unsigned int)vals[0]];
        int fpm = basic_game.fixed_point_multiplier;
        agent.action_slot[0].progress_28 = (float)(vals[1] % fpm) / (float)fpm;
    }
    break;
}

case 1745: // set agent attack/defend input state
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no) && (unsigned long long)(vals[1] + 2) <= 5 &&
        (unsigned long long)vals[2] <= 1)
    {
        Agent &agent = cur_mission->agents[(unsigned int)vals[0]];
        agent.field_9070 = (int)vals[1];
        agent.field_9074 = (int)vals[2];
    }
    break;
}

case 1753: // set AI agent field_9064 (milliseconds)
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no) && vals[1] >= 0)
    {
        Agent &agent = cur_mission->agents[(unsigned int)vals[0]];
        if (agent.controller == 1)
            agent.field_9064 = (float)vals[1] / 1000.0f;
    }
    break;
}

case 1768: // store agent action slot state
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no) && (unsigned long long)vals[2] <= 1)
        set_param(local_variables,
                  (long long)cur_mission->agents[(unsigned int)vals[1]].action_slot[vals[2]].state);
    break;
}

case 1770: // store agent team (clamped to 7)
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
    {
        unsigned int team = cur_mission->agents[(unsigned int)vals[1]].team;
        set_param(local_variables, team < 8 ? (long long)(int)team : 7);
    }
    break;
}

case 1804: // store agent item slot item id
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no) && (unsigned long long)vals[2] <= 7)
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].item_slot[vals[2]].item_id);
    break;
}

case 1881: // scene prop play sound
{
    int object_no = (int)vals[0];
    if (((bool (*)(int *))0x9de64d)(&object_no) && ((bool (*)(int))0x9ddab1)((int)vals[1]))
        cur_mission->mission_objects[(unsigned int)vals[0]].make_sound(true, (int)vals[1], (int)vals[2]);
    break;
}

case 1729: // agent has item equipped
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no) && ((bool (*)(int))0x9de007)((int)vals[1]))
    {
        Agent &agent = cur_mission->agents[(unsigned int)vals[0]];
        res = false;
        for (int i = 0; i < 10; i++)
            if (agent.item_slot[i].item_id == vals[1])
                res = true;
    }
    break;
}

case 1706: // agent is ally of the player agent
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
    {
        int player_no = cur_mission->player_agent_no;
        if (cur_mission->agents.is_valid(player_no))
            res = cur_mission->agents[(unsigned int)player_no].is_friend(
                cur_mission->agents[(unsigned int)vals[0]]);
    }
    break;
}

case 1720: // store agent hit points (percent, or raw when vals[2] == 1)
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
    {
        Agent &agent = cur_mission->agents[(unsigned int)vals[1]];
        if (vals[2] == 1)
            set_param(local_variables, (long long)agent.hit_points_f);
        else
            set_param(local_variables, (long long)(100.0f * agent.hit_points_f / agent.hit_points_base));
    }
    break;
}

case 1750: // agent play voice sound
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no) && ((bool (*)(int))0x9ddab1)((int)vals[1]))
    {
        bool flag = true;
        int sound_no = (int)vals[1];
        cur_mission->agents[(unsigned int)vals[0]].make_voice_sound(flag, sound_no, true);
    }
    break;
}

case 1794: // team get order position of a division
{
    int team_no = (int)vals[1];
    if (((bool (*)(int *))0x9dda65)(&team_no) && check_register_no((int)vals[0]))
    {
        int division = (int)vals[2];
        if (division > 8)
            division = 0;
        basic_game.position_registers[vals[0]].o = cur_mission->teams[vals[1]].groups[division].position;
    }
    break;
}

case 1825: // store agent weapon slot remaining ammo
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no) && (unsigned long long)vals[2] <= 3)
    {
        Item &item = cur_mission->agents[(unsigned int)vals[1]].item_slot[vals[2]];
        set_param(local_variables, (long long)(item.max_ammo() - item.b0));
    }
    break;
}

case 1851: // prop instance get starting position
    if (check_register_no((int)vals[0]))
    {
        int object_no = (int)vals[1];
        if (((bool (*)(int *))0x9de64d)(&object_no))
            basic_game.position_registers[vals[0]] = cur_mission->mission_objects[(unsigned int)vals[1]].m_9c;
    }
    break;

case 1726: // store agent wielded item in hand
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no) && (unsigned long long)vals[2] <= 1)
        set_param(local_variables,
                  (long long)cur_mission->agents[(unsigned int)vals[1]].get_weapon_item((int)vals[2]).item_id);
    break;
}

case 1731: // copy agent frame_900c to position register
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no) && check_register_no((int)vals[0]))
        basic_game.position_registers[vals[0]] = cur_mission->agents[(unsigned int)vals[1]].frame_900c;
    break;
}

case 1780: // entry point get position
    if (check_register_no((int)vals[0]) && (unsigned long long)vals[1] <= 0x7f && cur_mission != 0)
    {
        rglMatrix_frame &frame = *(rglMatrix_frame *)((char *)cur_mission + vals[1] * 0x138 + 0xad0);
        if (-100.0f > frame.o.z)
            frame.o.z = 0.0f;
        basic_game.position_registers[vals[0]] = frame;
    }
    break;

case 1781: // entry point set position
    if (check_register_no((int)vals[1]) && (unsigned long long)vals[0] <= 0x7f && cur_mission != 0)
    {
        rglMatrix_frame &frame = *(rglMatrix_frame *)((char *)cur_mission + vals[0] * 0x138 + 0xad0);
        frame = basic_game.position_registers[vals[1]];
        if (-100.0f > frame.o.z)
            frame.o.z = 0.0f;
    }
    break;

case 1819: // prune scene prop instance after seconds
{
    int object_no = (int)vals[0];
    if (((bool (*)(int *))0x9de64d)(&object_no) && vals[1] >= 0)
    {
        Mission_object &obj = cur_mission->mission_objects[(unsigned int)vals[0]];
        if (obj.prune)
        {
            float secs = (float)vals[1];
            obj.prune_after_secs(secs);
        }
    }
    break;
}

case 1862: // store scene prop animation running
{
    int object_no = (int)vals[1];
    if (((bool (*)(int *))0x9de64d)(&object_no) && cur_mission != 0)
    {
        if (cur_mission->mission_objects[(unsigned int)vals[1]].m_16c >= 0)
            set_param(local_variables, 1);
        else
            set_param(local_variables, 0);
    }
    break;
}

case 1977: // store agent item slot remaining ammo
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no) && (unsigned long long)vals[2] <= 7)
    {
        Item &item = cur_mission->agents[(unsigned int)vals[1]].item_slot[vals[2]];
        set_param(local_variables, (long long)(item.max_ammo() - item.b0));
    }
    break;
}

case 1813: // set scene prop entity flag 0x170
{
    int object_no = (int)vals[0];
    if (((bool (*)(int *))0x9de64d)(&object_no))
    {
        char *entity = (char *)cur_mission->mission_objects[(unsigned int)vals[0]].entity;
        if (vals[1] != 0)
            entity[0x170] = 1;
        else
            entity[0x170] = 0;
    }
    break;
}

case 1818: // set mission object field_278
{
    int object_no = (int)vals[0];
    if (((bool (*)(int *))0x9de64d)(&object_no))
        cur_mission->mission_objects[(unsigned int)vals[0]].m_278 = (int)vals[1];
    break;
}

case 1797: // set weather mode and fade
    if (cur_mission != 0)
    {
        *(int *)((char *)cur_mission + 0xd8cc) = (int)vals[0];
        *(float *)((char *)cur_mission + 0xd8c8) = (float)vals[1] * 0.01f;
        if (vals[1] > 50 && vals[0] != 0)
            *(int *)((char *)cur_mission + 0xd8c4) = 3;
    }
    break;

case 1704: // agent field_2c is zero?
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        res = *(int *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x2c) == 0;
    break;
}

case 1752: // agent stop running away
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        cur_mission->agents[(unsigned int)vals[0]].stop_running_away();
    break;
}

case 1809: // set agent float field_9440
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        *(float *)((char *)&cur_mission->agents[(unsigned int)vals[0]] + 0x9440) = (float)vals[1];
    break;
}

case 1714: // store agent field_120
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)*(int *)((char *)&cur_mission->agents[(unsigned int)vals[1]] + 0x120));
    break;
}

case 1715: // store agent field_124
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)*(int *)((char *)&cur_mission->agents[(unsigned int)vals[1]] + 0x124));
    break;
}

case 1716: // store agent field_978
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)*(int *)((char *)&cur_mission->agents[(unsigned int)vals[1]] + 0x978));
    break;
}

case 1911: // set the current mission template and reset its entries to the module values
{
    cur_game->field_14474 = (int)vals[0];
    Mission_template &mt = mission_templates[vals[0]];
    Mission_entry *entries = (Mission_entry *)mt.entries;
    for (int i = 0; i < mt.num_entries; i++)
    {
        Mission_entry &entry = entries[i];
        entry.field_8 = entry.default_field_8;
        entry.field_24 = entry.default_field_24;
        for (int j = 0; j < 10; j++)
            entry.items[j] = entry.default_items[j];
    }
    break;
}

case 1940: // set mission template entry field_8
    if (((bool (*)(int))0x9ddb2d)((int)vals[0]) && vals[1] >= 0 &&
        vals[1] < mission_templates[vals[0]].num_entries)
        ((Mission_entry *)mission_templates[vals[0]].entries)[vals[1]].field_8 = (int)vals[2];
    break;

case 1941: // clear mission template entry field_24
    if (((bool (*)(int))0x9ddb2d)((int)vals[0]) && vals[1] >= 0 &&
        vals[1] < mission_templates[vals[0]].num_entries)
        ((Mission_entry *)mission_templates[vals[0]].entries)[vals[1]].field_24 = 0;
    break;

case 1717: // store agent mission entry no
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].mission_entry_no);
    break;
}

case 1718: // store agent troop id
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].troop_no);
    break;
}

case 1719: // store agent item id
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].item.item_id);
    break;
}

case 1724: // store agent player no
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].player_no);
    break;
}

case 1736: // set agent field_9060
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        cur_mission->agents[(unsigned int)vals[0]].field_9060 = (float)vals[1] / 3.6f;
    break;
}

case 1738: // store agent ai state
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].ai_state);
    break;
}

case 1739: // store agent field_8bd0
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].field_8bd0);
    break;
}

case 1756: // store agent attached object
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].attached_object);
    break;
}

case 1761: // store number of enemies following agent
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables,
                  (long long)cur_mission->agents[(unsigned int)vals[1]].get_number_of_enemies_following());
    break;
}

case 1763: // store agent class
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].agent_class);
    break;
}

case 1764: // store agent field_90a0
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].field_90a0);
    break;
}

case 1765: // store agent client group no
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].group_no_client);
    break;
}

case 1783: // set agent special class
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
    {
        int cls = (int)vals[1];
        cur_mission->agents[(unsigned int)vals[0]].set_special_class(cls);
    }
    break;
}

case 1796: // set team relation (symmetric)
    if ((unsigned long long)vals[0] <= 7 && (unsigned long long)vals[1] <= 7 &&
        (unsigned long long)(vals[2] + 1) <= 2)
    {
        cur_mission->team_relations[vals[0]][vals[1]] = (int)vals[2];
        cur_mission->team_relations[vals[1]][vals[0]] = (int)vals[2];
    }
    break;

case 1806: // agent is AI with alarm set?
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
    {
        Agent &agent = cur_mission->agents[(unsigned int)vals[0]];
        res = agent.controller == 1 && (agent.alarm_flags & 1) != 0;
    }
    break;
}

case 1988: // set current tableau scene camera frame from position register
    if (check_register_no((int)vals[0]))
    {
        char *begin = *(char **)0x40f3ef8;
        char *end = *(char **)0x40f3f00;
        long long count = (end - begin) >> 3;
        if (count != 0)
        {
            char *scene = *(char **)(begin + (count - 1) * 8);
            *(rglMatrix_frame *)(scene + 0x4f0) = basic_game.position_registers[vals[0]];
            ((rglCamera *)(scene + 0x428))->compute_clip_planes();
        }
    }
    break;

case 1772: // store agent default class
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].get_default_class());
    break;
}

case 1773: // store agent class
{
    int agent_no = (int)vals[1];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
        set_param(local_variables, (long long)cur_mission->agents[(unsigned int)vals[1]].get_class());
    break;
}

case 1784: // store team hold-fire order for group class
{
    int team_no = (int)vals[1];
    if (((bool (*)(int *))0x9dda65)(&team_no))
    {
        int group_class = (int)vals[2];
        int team = (int)vals[1];
        set_param(local_variables, (long long)cur_mission->get_hold_fire_order_from_group_class(team, group_class));
    }
    break;
}

case 1785: // store team movement order for group class
{
    int team_no = (int)vals[1];
    if (((bool (*)(int *))0x9dda65)(&team_no))
    {
        int group_class = (int)vals[2];
        int team = (int)vals[1];
        set_param(local_variables, (long long)cur_mission->get_order_from_group_class(team, group_class));
    }
    break;
}

case 1786: // store team riding order for group class
{
    int team_no = (int)vals[1];
    if (((bool (*)(int *))0x9dda65)(&team_no))
    {
        int group_class = (int)vals[2];
        int team = (int)vals[1];
        set_param(local_variables, (long long)cur_mission->get_riding_order_from_group_class(team, group_class));
    }
    break;
}

case 1787: // store team blunt-weapons order for group class
{
    int team_no = (int)vals[1];
    if (((bool (*)(int *))0x9dda65)(&team_no))
    {
        int group_class = (int)vals[2];
        int team = (int)vals[1];
        set_param(local_variables, (long long)cur_mission->get_use_only_blunt_weapons_order_from_group_class(team, group_class));
    }
    break;
}

case 1802: // agent clear relation overrides
{
    int agent_no = (int)vals[0];
    if (((bool (*)(int *))0x9de5b2)(&agent_no))
    {
        Agent &agent = cur_mission->agents[(unsigned int)vals[0]];
        agent.has_relation_overrides = false;
        agent.relation_agents.clear();
        agent.relations.clear();
    }
    break;
}
