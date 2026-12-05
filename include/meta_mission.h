#ifndef WBRE_META_MISSION_H
#define WBRE_META_MISSION_H

#include "game.h"

static __attribute__((noinline)) int meta_mission_party_valid(rglHash_vector<Party> &parties, int id)
{
    return parties.is_valid(id);
}

class Meta_mission
{
  public:
    ~Meta_mission() {}

    // When a party's side mission ends, walk its stacks up to the first one
    // flagged with bit 0 (or the last stack when there is none) and clamp the
    // hit points of any hero troop whose health went negative back to zero.
    // WBRE_EQUIV _ZN12Meta_mission25process_party_mission_endEi: pure register allocation - target keeps the stack base in rdi and troop_kinds in rsi (ours rsi/rdi, flags temp esi/edi) and orders the stack-count cmp (i,n) vs (n,i); every operation and branch is identical
    void process_party_mission_end(int party_no)
    {
        Party &party = cur_game->parties[party_no];
        int n = party.num_stacks;
        if (n > 0 && (party.stacks[0].flags & 1) == 0)
        {
            int i = 0;
            do
                i++;
            while (i < n && (party.stacks[i].flags & 1) == 0);
            n = i;
            for (i = 0; i < n; i++)
            {
                Troop_kind &tk = cur_game->troop_kinds[party.stacks[i].troop];
                if ((tk.flags & 0x10) && tk.health < 0.0f)
                    tk.health = 0.0f;
            }
        }
    }

    // WBRE_WIP _ZN12Meta_mission21finalize_meta_missionEv: identical calls, field offsets, loop bounds and [demoted seed=0x1c5e594ae2cb1ca0: run #8 (rand): stop mismatch: target=steps vs ours=fault:0xffffee5162bf4]
    // values (party validity/process_wounded_heroes/get_total_counts/terminate/upgradeable count and message);
    // GCC lays the first process_wounded_heroes loop out inline, differing in register allocation and in the
    // block ordering of the empty-party paths.
    void finalize_meta_mission()
    {
        if (!f40)
            return;
        f40 = false;

        int main_party = cur_game->main_party;
        if (main_party < cur_game->parties.end_id && meta_mission_party_valid(cur_game->parties, main_party))
        {
            Party &party = cur_game->parties[main_party];
            for (int i = 0; i < party.num_stacks; i++)
            {
                Party_stack &stack = party.stacks[i];
                if ((cur_game->troop_kinds[stack.troop].flags & 0x10) && stack.cap != 0)
                    stack.cap = 0;
            }
        }

        int party_no = parties[field_138];
        if (party_no >= 0 && party_no < cur_game->parties.end_id &&
            meta_mission_party_valid(cur_game->parties, party_no))
        {
            cur_game->process_wounded_heroes(party_no);
            cur_game->parties[party_no].flag_288 = 1;

            int num_members = 0;
            int num_wounded = 0;
            int num_prisoners = 0;
            int num_heroes = 0;
            cur_game->get_total_counts_in_party_aux(party_no, num_members, num_wounded, num_prisoners,
                                                    num_heroes);
            if (num_members < 1)
            {
                cur_game->parties[party_no];
                cur_game->parties[party_no];
            }
        }

        if (f2c8)
        {
            int party_no2 = parties[1 - field_138];
            if (party_no2 >= 0 && party_no2 < cur_game->parties.end_id &&
                meta_mission_party_valid(cur_game->parties, party_no2))
            {
                cur_game->process_wounded_heroes(party_no2);
                cur_game->parties[party_no2].flag_288 = 1;

                int num_members = 0;
                int num_wounded = 0;
                int num_prisoners = 0;
                int num_heroes = 0;
                cur_game->get_total_counts_in_party_aux(party_no2, num_members, num_wounded, num_prisoners,
                                                        num_heroes);
                if (num_members < 1)
                    cur_game->parties[party_no2];
            }
        }

        if (f14 == 3 || (f164 & 1))
            cur_game->events[f8 >> 4][f8 & 0xf].terminate();

        Party &main_party_ref = cur_game->parties[cur_game->main_party];
        main_party_ref.visibility = -1;
        main_party_ref.behavior = 0;

        int n = main_party_ref.num_stacks;
        int upgradeable = 0;
        if (n > 0 && (main_party_ref.stacks[0].flags & 1) == 0)
        {
            int i = 0;
            do
                i++;
            while (i < n && (main_party_ref.stacks[i].flags & 1) == 0);
            n = i;
            for (i = 0; i < n; i++)
            {
                if ((cur_game->troop_kinds[main_party_ref.stacks[i].troop].flags & 0x10) == 0)
                    upgradeable += main_party_ref.stacks[i].num_upgradeable;
            }
        }

        if (f168 < upgradeable)
        {
            rglString id("ui_some_soldiers_are_ready_to_upgrade");
            rgl_window_manager.post_qued_msg_line(language_manager.get_text(id), 0xffbbffbb);
        }

        cur_game->parties[cur_game->main_party].flag_288 = 1;
    }

  private:
    int parties[2]; // 0x000 party ids for the two sides
    int f8;         // 0x008 Map_event index
    char pad_c[0x14 - 0xc];
    int f14; // 0x014
    char pad_18[0x40 - 0x18];
    bool f40; // 0x040 finalized flag
    char pad_41[0x138 - 0x41];
    int field_138; // 0x138 current side (0/1)
    char pad_13c[0x164 - 0x13c];
    unsigned int f164; // 0x164 flags
    int f168;          // 0x168 last reported upgradeable count
    char pad_16c[0x2c8 - 0x16c];
    bool f2c8; // 0x2c8 second side participates
};

#endif