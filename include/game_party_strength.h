// Combined party strength: Game::get_total_party_strength walks a party's
// stacks (and, recursively, those of every party attached to it) and adds up a
// score per fighting troop. Kept in its own header because it reads the two
// campaign health options at fixed offsets (see game_party_counts.h).

#ifndef WBRE_GAME_PARTY_STRENGTH_H
#define WBRE_GAME_PARTY_STRENGTH_H

#include "game_party_counts.h"

// A troop scores (level + 12)^2 * 0.01; a hero scores that only while it is
// healthy enough to fight, everyone else scores it per unwounded member.
// WBRE_EQUIV _ZN4Game24get_total_party_strengthEi: same walks, comparisons and float operations; the target hoists the stack-array pointer once and keeps the hash lookup out of line, so only code size and register allocation differ
__attribute__((noinline)) inline float Game::get_total_party_strength(int party_no)
{
    float total = 0.0f;
    if ((unsigned)party_no < (unsigned)parties.end_id && game_party_is_valid(parties, party_no))
    {
        Party &party = parties[party_no];
        for (int i = 0; i < party.num_stacks; i++)
        {
            Party_stack &stack = party.stacks[i];
            if (stack.flags & 1)
                continue;
            const Troop_kind &troop = troop_kinds[stack.troop];
            float score = troop.level + 12.0f;
            score = score * (score * 0.01f);
            if (troop.flags & 0x10)
            {
                if (troop.health >= (stack.troop == player_troop
                                         ? module_ini_options.min_player_health_to_fight
                                         : module_ini_options.min_hero_health_to_fight))
                    total += score;
            }
            else
                total += score * (float)(stack.cur - stack.cap);
        }
        for (int i = 0; i < (int)parties[party_no].attached_parties.size(); i++)
            total += get_total_party_strength(parties[party_no].attached_parties[i]);
    }
    return total;
}

#endif // WBRE_GAME_PARTY_STRENGTH_H
