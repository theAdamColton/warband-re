// Game::party_join_party: moves every member of one party into another and
// re-seeds the member appearance table when the target is the player's party.
// Kept in its own header because it inlines the rglHash_vector<Party> lookup
// (with the target's probe order) alongside the seed arithmetic.

#ifndef WBRE_GAME_PARTY_JOIN_H
#define WBRE_GAME_PARTY_JOIN_H

#include "game.h"

// WBRE_EQUIV _ZN4Game16party_join_partyEiib: identical lookups, seed arithmetic and loops; GCC keeps the stack pointer in a register and schedules the seed blocks differently (register allocation / frame layout only)
inline void Game::party_join_party(int party_a, int party_b, bool flip_hero_flag)
{
    Party &source = parties[party_a];
    Party &target = parties[party_b];
    if (source.num_stacks > 0)
    {
        for (int i = 0; i < source.num_stacks; i++)
        {
            Party_stack &stack = source.stacks[i];
            int kind = stack.flags;
            if (flip_hero_flag)
                kind = (kind & 1) ? kind & ~1 : kind | 1;
            int slot = target.add_member(stack.troop, stack.cur, kind, 0, false);
            if (party_b == main_party && (unsigned)slot < 0x20)
            {
                int cur = stack.cur;
                if (cur <= 0x1f)
                {
                    for (int j = cur; j < 0x20; j++)
                        member_seeds[slot][j] = member_seeds[slot][j - cur];
                }
                if (cur > 0)
                {
                    int count = (cur > 0x1f) ? 0x20 : cur;
                    for (int j = 0; j < count; j++)
                    {
                        int seed;
                        if (party_a == main_party)
                            seed = ((unsigned)i < 0x20) ? member_seeds[i][j] : -1;
                        else
                        {
                            if (party_a < 0)
                                seed = -447;
                            else
                            {
                                Party &src2 = game_party_ref(parties, (unsigned)party_a);
                                seed = src2.stacks[i].troop * 447;
                            }
                            seed += party_a * 31671;
                            seed += j + 17883;
                        }
                        member_seeds[slot][j] = seed;
                    }
                }
            }
        }
    }
    remove_party(party_a);
}

#endif // WBRE_GAME_PARTY_JOIN_H