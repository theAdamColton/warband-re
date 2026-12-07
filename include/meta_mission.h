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

    // Applies the result flags of a finished meta-mission battle: optionally
    // selects one side's enemy party (bits 0x10/0x20), folds in the side flags
    // and difficulty adjustment, and then processes every dead party. The
    // second parameter is unused by the target.
    // WBRE_EQUIV _ZN12Meta_mission20apply_mission_resultEii: identical calls, field offsets, guards and values; the target keeps Game::compute_number_advantage, rglHash_vector<Party>::operator[]/is_valid and the discarded count_members(0x110) results as calls while standalone GCC inlines compute_number_advantage (three copies) and folds the empty num_stacks loop, so only codegen differs
    void apply_mission_result(int flags, int unused)
    {
        int entry_f1c = f1c;
        if (flags & 1)
            f20 = 1;
        if (flags & 2)
            f20 = 1;
        if (flags & 4)
            f3c |= 1;

        if (flags & 0x10)
        {
            if (f14 != 4)
                f24 = 0;
            if (parties[1] >= 0)
            {
                if (f14 == 4)
                {
                    field_138 = 1;
                    f144 = 1;
                    f10 = (f10 & 0xffffffef) | 4;
                }
                else
                {
                    f10 &= 0xffffffef;
                    field_138 = 1;
                    f144 = 1;
                }
                int enemies = cur_game->parties[parties[1]].count_members(0x10);
                if (enemies > 3)
                    f28 = (enemies > 10) ? 2 + (enemies > 50) : 1;
                else
                    f28 = 0;
                int adv = cur_game->compute_number_advantage(cur_game->main_party, parties[field_138],
                                                             parties[1 - field_138]);
                f1c = adv;
                if (adv > 6)
                    f1c = 6;
                else if (adv < -32)
                    f1c = -32;
            }
        }
        if (flags & 0x20)
        {
            if (f14 != 4)
                f24 = 1;
            if (parties[0] >= 0)
            {
                f10 &= 0xffffffef;
                field_138 = 0;
                f144 = 1;
                int enemies = cur_game->parties[parties[0]].count_members(0x10);
                if (enemies > 3)
                    f28 = (enemies > 10) ? 2 + (enemies > 50) : 1;
                else
                    f28 = 0;
                int adv = cur_game->compute_number_advantage(cur_game->main_party, parties[field_138],
                                                             parties[1 - field_138]);
                f1c = adv;
                if (adv > 6)
                    f1c = 6;
                else if (adv < -32)
                    f1c = -32;
            }
        }

        if (flags & 0x1000)
            f10 &= 0xfffffffb;
        else if (flags & 0x2000)
            f10 |= 4;
        if (flags & 0x4000)
            f10 &= 0xfffffff7;
        else if (flags & 0x8000)
            f10 |= 8;
        if (flags & 0x40)
        {
            f10 |= 0xa0;
            f2c8 = 1;
        }

        if ((f14 == 3 || f14 == 4) && !(f10 & 0x10))
        {
            int n = (flags >> 8) & 0xf;
            if (n > 8)
                n = 8 - n;
            f1c = n + cur_game->compute_number_advantage(cur_game->main_party, parties[field_138],
                                                         parties[1 - field_138]);
            cur_game->parties[cur_game->main_party].count_members(0x110);
            int party_no = parties[field_138];
            if ((unsigned)party_no < (unsigned)cur_game->parties.end_id &&
                game_party_is_valid(cur_game->parties, party_no))
                cur_game->parties[party_no].count_members(0x110);
            if (f14 == 4)
            {
                int party_no2 = parties[1 - field_138];
                if ((unsigned)party_no2 < (unsigned)cur_game->parties.end_id &&
                    game_party_is_valid(cur_game->parties, party_no2))
                    cur_game->parties[party_no2].count_members(0x110);
            }
            if (f1c > 6)
                f1c = 6;
            f27c = f1c - entry_f1c;

            for (int i = 0; i < cur_game->parties[cur_game->main_party].num_stacks; i++)
            {
            }

            int num_members = 0;
            int num_wounded = 0;
            int num_prisoners = 0;
            int num_heroes = 0;
            cur_game->get_total_counts_in_party_aux(parties[field_138], num_members, num_wounded,
                                                    num_prisoners, num_heroes);
            if (f14 == 4)
            {
                int num_members2 = 0;
                int num_wounded2 = 0;
                int num_prisoners2 = 0;
                int num_heroes2 = 0;
                cur_game->get_total_counts_in_party_aux(parties[1 - field_138], num_members2, num_wounded2,
                                                        num_prisoners2, num_heroes2);
            }
            if ((f10 & 0x80) || f2c8)
            {
                if ((flags & 0x2000000) || (num_heroes >= 0 && f2c4 <= 0))
                {
                    f164 = 0x143;
                    f18 = 1;
                    f20 = 1;
                }
            }
        }

        cur_game->process_dead(cur_game->main_party);
        if (parties[0] >= 0)
            cur_game->process_dead(parties[0]);
        if (parties[1] >= 0)
            cur_game->process_dead(parties[1]);
        if (f20 && !f21)
        {
            f21 = 1;
            f3c |= 0x200;
            cur_game->flag_141c4 = 0;
        }
    }

    // Picks the enemy side of a meta-mission: records the requested side, then
    // ranks the enemy party by how many of its members are still fighting and
    // stores that ranking in f28. The advantage of the two sides' forces is then
    // computed from the main party, the selected side and the other side.
    // WBRE_EQUIV _ZN12Meta_mission11select_sideEi: same side bookkeeping, enemy-strength class,
    // advantage formula (counts, clamps, leader skills) and the [-20,6] clamp; the target tests
    // f14 first and keeps the probe/end_id values in registers, while standalone GCC hoists
    // 1-side, reloads the side party ids after the is_valid call and lays the duplicated
    // skill/advantage blocks out differently, so only codegen differs
    void select_side(int side)
    {
        int other = 1 - side;
        if (f14 != 4)
            f24 = side;
        int party_no = parties[other];
        if (party_no < 0)
            return;
        f10 &= 0xffffffef;
        field_138 = other;
        f144 = 1;
        if (f14 == 4 && other == 1)
            f10 |= 4;

        Game *game = cur_game;
        int enemies = get_party_ref(game->parties, party_no).count_members(0x10);
        if (enemies > 3)
            f28 = (enemies > 10) ? 2 + (enemies > 50) : 1;
        else
            f28 = 0;

        int party_a = game->main_party;
        int party_b = parties[field_138];
        int party_c = parties[1 - field_138];

        int num_members = 0;
        int wounded = 0;
        int prisoners = 0;
        int heroes = 0;
        float strength_b = 0.0f;
        if ((unsigned)party_b < (unsigned)game->parties.end_id && game_party_is_valid(game->parties, party_b))
        {
            game->get_total_counts_in_party_aux(party_b, num_members, wounded, prisoners, heroes);
            strength_b = (float)(num_members - wounded);
        }
        float strength_a = 0.0f;
        if ((unsigned)party_a < (unsigned)game->parties.end_id && game_party_is_valid(game->parties, party_a))
            strength_a = (float)game->parties[party_a].count_members(0x110);
        float strength_c = 0.0f;
        if (party_c >= 0 && (unsigned)party_c < (unsigned)game->parties.end_id &&
            game_party_is_valid(game->parties, party_c))
        {
            game->get_total_counts_in_party_aux(party_c, num_members, wounded, prisoners, heroes);
            strength_c = (float)(num_members - wounded);
        }

        float ratio = (strength_c + strength_a) / strength_b;
        if (ratio >= 1.0f)
            ratio = ratio - 1.0f;
        else
            ratio = 1.0f - 1.0f / ratio;

        float size = (strength_c + strength_a + strength_b) / 50.0f;
        float scale = size;
        if (size < 0.5f)
            scale = 0.5f;
        else if (scale > 1.0f)
            scale = 1.0f;

        float value = ratio * scale;
        float base = floorf(value);
        int result = (int)base;
        if (!(value - base <= 0.5f))
            result++;

        if ((unsigned)party_a < (unsigned)game->parties.end_id && game_party_is_valid(game->parties, party_a))
            result += game->parties[party_a].get_skill_level(0xf) / 2;
        if ((unsigned)party_b < (unsigned)game->parties.end_id && game_party_is_valid(game->parties, party_b))
            result -= game->parties[party_b].get_skill_level(0xf) / 2;

        if (result < -20)
            f1c = -20;
        else
        {
            if (result > 20)
                result = 20;
            f1c = (result > 6) ? 6 : result;
        }
    }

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

    // WBRE_EQUIV _ZN12Meta_mission21finalize_meta_missionEv: identical calls, field offsets, guards and values; the target keeps rglHash_vector::is_valid (0xebaf00) and operator[] as calls and duplicates the two empty-party paths, standalone GCC inlines the lookups and shares the blocks, so only codegen differs
    void finalize_meta_mission()
    {
        if (!f40)
            return;
        f40 = false;

        int main_party = cur_game->main_party;
        if ((unsigned int)main_party < (unsigned int)cur_game->parties.end_id &&
            meta_mission_party_valid(cur_game->parties, main_party))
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
        if ((unsigned int)party_no < (unsigned int)cur_game->parties.end_id &&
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
            if ((unsigned int)party_no2 < (unsigned int)cur_game->parties.end_id &&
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
    char pad_c[4];  // 0x00c
    int f10;        // 0x010 flags (bit 2: side 1 is the enemy)
    int f14;        // 0x014 mission mode
    int f18;        // 0x018 set with f164 when a side's result is applied
    int f1c;        // 0x01c computed side advantage, clamped to [-20, 6]
    char f20;       // 0x020 result-applied flag
    char f21;       // 0x021 post-result bookkeeping flag
    char pad_22[2]; // 0x022
    int f24;        // 0x024 side last asked for by the script
    int f28;        // 0x028 strength class of the enemy party (0..3)
    char pad_2c[0x3c - 0x2c];
    unsigned int f3c; // 0x03c flags
    bool f40;         // 0x040 finalized flag
    char pad_41[0x138 - 0x41];
    int field_138;   // 0x138 current side (0/1)
    char pad_13c[8]; // 0x13c
    int f144;        // 0x144 side selected
    char pad_148[0x164 - 0x148];
    unsigned int f164; // 0x164 flags
    int f168;          // 0x168 last reported upgradeable count
    char pad_16c[0x27c - 0x16c];
    int f27c; // 0x27c advantage delta of the last applied result
    char pad_280[0x2c4 - 0x280];
    int f2c4;  // 0x2c4
    bool f2c8; // 0x2c8 second side participates
};

#endif