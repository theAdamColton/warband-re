// Out-of-line definition of Party::get_insertion_pos_for_member. It lives in
// its own header so that Party::add_member (defined in party.h) keeps a real
// call to it instead of inlining the whole loop nest at every call site.

#ifndef WBRE_PARTY_INSERTION_H
#define WBRE_PARTY_INSERTION_H

#include "party.h"

// WBRE_EQUIV _ZN5Party28get_insertion_pos_for_memberEiib: codegen only; GCC picks different registers for the stack loops and splits the zero-stack limit path instead of sharing the subtraction
inline int Party::get_insertion_pos_for_member(int troop, int kind, bool require_space)
{
    if (flags & 0x100000)
    {
        int limit;
        int occupied = 0;
        if (kind & 1)
        {
            limit = get_limit_prisoner_members();
            for (int i = 0; i < num_stacks; i++)
            {
                if (stacks[i].flags & 1)
                    occupied += stacks[i].cur;
            }
        }
        else
        {
            limit = get_limit_companion_members();
            for (int i = 0; i < num_stacks; i++)
            {
                if (stacks[i].flags & 1)
                    break;
                occupied += stacks[i].cur;
            }
        }
        int remaining = limit - occupied;
        if (!require_space || remaining > 0)
        {
        }
        else
        {
            return -1;
        }
    }
    for (int i = 0; i < num_stacks; i++)
    {
        if (stacks[i].troop == troop && ((stacks[i].flags ^ kind) & 1) == 0)
            return i;
    }
    if (num_stacks > 0x1ff)
        return -1;
    return num_stacks;
}

#endif // WBRE_PARTY_INSERTION_H
