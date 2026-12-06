// Out-of-line definition of Party::add_member. It lives in its own header so
// that the call to Party::get_insertion_pos_for_member (defined in
// party_insertion.h) stays a real call instead of being inlined here.

#ifndef WBRE_PARTY_ADD_H
#define WBRE_PARTY_ADD_H

#include <algorithm>

#include "party.h"

// WBRE_EQUIV _ZN5Party10add_memberEiiiib: codegen only; GCC keeps num_stacks in a different register, folds the equal-capacity vector branch and orders the failure block differently [demoted seed=0x5a70a58fca4da1ea: run #4 (ptr): written pages differ: target_only=[] ours_only=['0x7c824000']]
// Append a stack of the given troop or merge into the existing stack of the
// same troop/kind. Returns its index, or -1 when the party has no room.
inline int Party::add_member(int troop, int count, int kind, int wounded, bool no_limit)
{
    if (count == 0)
        return 0;
    int pos = get_insertion_pos_for_member(troop, kind, !no_limit);
    if (pos < 0)
    {
        pos = -1;
    }
    else
    {
        stacks.resize(std::max(num_stacks + 1, 0x20));
        if (pos == num_stacks)
        {
            stacks.resize(std::max(pos + 1, 0x20));
            num_stacks = pos + 1;
            Party_stack &s = stacks[pos];
            s.flags = kind;
            s.num_upgradeable = 0;
            s.f0c = 0;
            s.xp = 0;
            s.troop = troop;
            s.cur = count;
            s.cap = wounded;
            if (!(kind & 1))
                raise_stack_to_non_prisoner(pos);
        }
        else
        {
            stacks[pos].cur += count;
            stacks[pos].cap += wounded;
        }
    }
    flag_288 = 1;
    return pos;
}

#endif // WBRE_PARTY_ADD_H
