// Party member counts: Game::get_total_counts_in_party_aux walks a party's
// stacks (and, recursively, the stacks of every party attached to it) and
// accumulates the member totals. Kept in its own header because it reads two
// campaign options at fixed offsets; game.h itself must not declare the
// options object (several translation units give it a different local layout).

#ifndef WBRE_GAME_PARTY_COUNTS_H
#define WBRE_GAME_PARTY_COUNTS_H

#include "game.h"

namespace wbre
{
struct Game_ini_options
{
    char pad_0[0xcc];
    float min_hero_health_to_fight;   // 0xcc a wounded hero below this does not fight
    float min_player_health_to_fight; // 0xd0 the same for the player
};
} // namespace wbre

extern wbre::Game_ini_options module_ini_options;

// WBRE_EQUIV _ZN4Game29get_total_counts_in_party_auxEiRiS0_S0_S0_: the target hoists the
// rglHash_vector end_id guard and calls its split-off lookup (0xe6b2e0); compiled
// standalone these headers fully inline is_valid, and noinline keeps the recursive
// self-call out of line (target calls itself too) - codegen-only difference.
__attribute__((noinline)) inline void Game::get_total_counts_in_party_aux(int party_no, int &num_members,
                                                                          int &num_wounded,
                                                                          int &num_prisoners, int &num_heroes)
{
    if (parties.is_valid(party_no))
    {
        for (int i = 0; i < parties[party_no].num_stacks; i++)
        {
            if (parties[party_no].stacks[i].flags & 1)
                num_prisoners += parties[party_no].stacks[i].cur;
            else
            {
                num_members += parties[party_no].stacks[i].cur;
                if (!(troop_kinds[parties[party_no].stacks[i].troop].flags & 0x10))
                    num_wounded += parties[party_no].stacks[i].cap;
                else
                {
                    num_heroes++;
                    if (troop_kinds[parties[party_no].stacks[i].troop].health <
                        (parties[party_no].stacks[i].troop == player_troop
                             ? module_ini_options.min_player_health_to_fight
                             : module_ini_options.min_hero_health_to_fight))
                        num_wounded++;
                }
            }
        }
        for (int i = 0; i < (int)parties[party_no].attached_parties.size(); i++)
            get_total_counts_in_party_aux(parties[party_no].attached_parties[i], num_members, num_wounded,
                                          num_prisoners, num_heroes);
    }
}

#endif // WBRE_GAME_PARTY_COUNTS_H
