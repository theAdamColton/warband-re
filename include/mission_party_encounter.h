// Mission::start_new_party_encounter_mission resets a large part of the game
// state when a party-encounter mission starts. Kept in its own header (like
// game_party_strength.h) because it needs the rgl_sound_manager object and the
// terrain generator address, and because its Agent_group_class helper would
// clash with the file-local class of the same name in src/game/agent_group.cpp.

#ifndef WBRE_MISSION_PARTY_ENCOUNTER_H
#define WBRE_MISSION_PARTY_ENCOUNTER_H

#include "mission.h"
#include "rgl_sound_manager.h"

// The terrain generator object (~16 MB); start_new_party_encounter_mission
// resets part of its body through this address.
struct Terrain_gen_data;
extern Terrain_gen_data terrain_gen;

// A group (troop class) of a team, 0x10c0 bytes (agent_group.cpp names the
// leader fields). Only the fields the team reset writes are named;
// construction starts the four order timers.
class Agent_group_class
{
  public:
    Agent_group_class()
    {
        for (int t = 0; t < 4; t++)
        {
            *(int *)(data + 0x18 + t * 0x10) = 2;
            *(unsigned long *)(data + 0x20 + t * 0x10) = rgl_cur_msec[2];
        }
    }

    char data[0x10c0];
};

// Resets a team (an Agent_group: the team number, then its classes) to nine
// fresh classes.
static void init_team_groups(char *team, const int &team_no)
{
    *(int *)(team + 0) = team_no;
    std::vector<Agent_group_class> *groups = (std::vector<Agent_group_class> *)(team + 8);
    groups->clear();
    for (int i = 0; i < 9; i++)
    {
        groups->push_back(Agent_group_class());
        char *g = groups->back().data;
        *(float *)(g + 0x60) = 20.0f;
        *(float *)(g + 0x64) = 20.0f;
        *(float *)(g + 0x68) = 20.0f;
        *(int *)(g + 0x04) = 0;
        *(int *)(g + 0x08) = 0;
        *(int *)(g + 0x0c) = 3;
        *(int *)(g + 0x10) = 1;
        *(int *)(g + 0x58) = 0;
        *(int *)(g + 0x00) = -1;
        *(int *)(g + 0x5c) = -1;
        *(float *)(g + 0x88) = 0;
        *(float *)(g + 0x8c) = 0.001f;
        *(int *)(g + 0x90) = 0;
        *(int *)(g + 0x9c) = 4;
        *(int *)(g + 0xa0) = 2;
        *(rglVec3 *)(g + 0xa4) = *(rglVec3 *)(g + 0x60);
        *(long long *)(g + 0x80) = 0;
        *(int *)(g + 0x70) = 0;
        *(int *)(g + 0x74) = 0;
        *(int *)(g + 0x78) = 0;
        *(int *)(g + 0xb4) = -1;
        *(int *)(g + 0x98) = 0;
        *(int *)(g + 0xb8) = 0;
    }
}

// Starts a new "party encounter" mission: stores the template/scene/battle
// arguments, collects the parties attached to the two entry parties (and to
// the player's party) into the two side lists, resets the mission-object and
// fade-out pools, the team-relation matrix, every team's group orders, the
// weather/sky defaults and parts of the terrain generator (shadow grid, track
// slots, counted buffers), stops all sounds, clears the mission string and --
// outside multiplayer with the backup-equipment flag set -- copies the player
// troop's inventory into the mission's item-slot backups.
// WBRE_EQUIV _ZN7Mission33start_new_party_encounter_missionEiiiiPiii: identical statements, calls, offsets,
// loop bounds and reset order (the three get_all_attached_parties_aux calls, the two rglStable_vector
// resets with their free_ids refills, the team-relation matrix, the 251 team resets through the same
// static init_team_groups helper calling the same vector<Agent_group_class>::_M_emplace_back_aux, the
// terrain-grid/counter clears, stop_all_sounds, the empty-string assignment and the troop-inventory
// copy); GCC 5.4 keeps more live values in callee-saved registers (bigger frame, different branch
// polarity around the aux-call guards) so only codegen differs
inline void Mission::start_new_party_encounter_mission(int template_no, int scene, int field_c, int field_d,
                                                       int *party_nos, int count_state, int side_count)
{
    mission_template_no = template_no;
    field_d774 = field_d;
    scene_no = scene;
    field_c860 = field_c;
    attached_counts[0] = 0;
    attached_counts[1] = 0;
    field_cc70 = count_state;
    if (party_nos[0] >= 0)
        cur_game->get_all_attached_parties_aux(party_nos[0], attached_parties[0], attached_counts[0]);
    if (party_nos[1] >= 0)
    {
        attached_counts[1] = 0;
        cur_game->get_all_attached_parties_aux(party_nos[1], attached_parties[1], attached_counts[1]);
    }
    field_cc74 = side_count;
    int side = 1 - side_count;
    cur_game->get_all_attached_parties_aux(cur_game->main_party, attached_parties[side],
                                           attached_counts[side]);
    field_cda8 = 0;
    mission_objects.free_ids.clear();
    for (int i = 0; i < mission_objects.num_allocated; i++)
    {
        mission_objects[i].valid = 0;
        mission_objects.free_ids.push_back(i);
    }
    *(int *)((char *)&mission_objects + 0x3c) = 0;
    *(int *)((char *)&mission_objects + 0x38) = 0;
    mission_objects.num = 0;
    fading_out_entities.free_ids.clear();
    for (int i = 0; i < fading_out_entities.num_allocated; i++)
    {
        fading_out_entities[i].valid = 0;
        fading_out_entities.free_ids.push_back(i);
    }
    fading_out_counter = 0;
    *(int *)((char *)&fading_out_entities + 0x38) = 0;
    fading_out_entities.num = 0;
    field_d77c = mission_templates[mission_template_no].flags;
    field_d7a8 = 0;
    no_agent_sounds = true;
    cur_game->field_14468 = -1;
    cur_game->field_1446c = -1;
    cur_game->field_14470 = 0;
    cur_game->field_14474 = 0;
    cur_game->field_14484 = 0;
    cur_game->field_14485 = 0;
    field_d8e8 = -1;
    player_agent_no = -1;
    field_d4 = -1;
    field_4c0 = 0;
    for (int t = 0; t < 8; t++)
    {
        int *row = team_relations[t];
        *(int *)((char *)row - 4) = t;
        for (int c = 0; c < 8; c++)
            row[c] = (c == 7 || t == 7) ? 0 : (c == t ? 1 : -1);
        *(long long *)&row[11] = *(long long *)&row[9];
    }
    for (int i = 0; i < 0xfb; i++)
        init_team_groups((char *)&teams[i] + 8, i);
    field_d8ec = 1.0f;
    field_d8f0 = 0.0f;
    field_d8f4 = 0.0f;
    field_d8fc = 0.0f;
    field_d900 = 1.0f;
    field_d904 = 0.0f;
    field_d90c = 0.0f;
    field_d910 = 0.0f;
    field_d914 = 1.0f;
    camera_position.x = 0.0f;
    camera_position.y = 0.0f;
    camera_position.z = 0.0f;
    char *tg = (char *)&terrain_gen;
    char *zero = tg + 0xfb7458;
    char *zero_end = tg + 0xfb8010;
    char *slot = tg + 0xb0;
    do
    {
        char *zero_inner_end = zero + 0xc8;
        *(int *)slot = 0;
        *(int *)(slot + 4) = 0;
        *(int *)(slot + 8) = 0;
        *(long long *)(slot + 0x10) = 0;
        *(long long *)(slot + 0x18) = 0;
        *(float *)(slot + 0x20) = 1.0f;
        do
        {
            *(long long *)zero = 0;
            *(long long *)(zero + 8) = 0;
            zero += 0x28;
            *(long long *)(zero - 0x18) = 0;
            *(long long *)(zero - 0x10) = 0;
            *(long long *)(zero - 8) = 0;
        } while (zero != zero_inner_end);
        slot += 0xc0;
    } while (zero != zero_end);
    char *grid = tg + 0xfb7390;
    char *grid_end = tg + 0xfb7458;
    do
    {
        *(long long *)grid = 0;
        *(long long *)(grid + 8) = 0;
        grid += 0x28;
        *(long long *)(grid - 0x18) = 0;
        *(long long *)(grid - 0x10) = 0;
        *(long long *)(grid - 8) = 0;
    } while (grid != grid_end);
    *(int *)(tg + 0xf929e8) = 0;
    *(int *)(tg + 0xf929fc) = 0;
    *(int *)(tg + 0xf921b8) = 0;
    *(int *)(tg + 0xf921cc) = 0;
    *(int *)(tg + 0xf925d0) = 0;
    *(int *)(tg + 0xf925e4) = 0;
    *(int *)(tg + 0xf92e00) = 0;
    *(int *)(tg + 0xf92e14) = 0;
    *(int *)(tg + 0xfb72ac) = 0;
    *(int *)(tg + 0xfb72b0) = 0;
    rgl_sound_manager.stop_all_sounds(false);
    void **ceb0 = (void **)field_ceb0_ptrs;
    if (ceb0[1] != ceb0[0])
        ceb0[1] = ceb0[0];
    announce_reinforcements = 0;
    announce_enemies = 0;
    *reinterpret_cast<rglString *>((char *)this + 0x59be0) = "";
    last_key_press = 0;
    if (basic_game.mode == 0 && ((field_d77c >> 16) & 1))
    {
        const Troop_kind &troop = cur_game->troop_kinds[cur_game->player_troop];
        for (int i = 0; i < 0x60; i++)
        {
            if (i < 10)
                extra_item_slots[i] = troop.f_1008[i];
            item_slots[i] = troop.inv[i];
        }
    }
}

#endif // WBRE_MISSION_PARTY_ENCOUNTER_H