// Out-of-line definition of Party::raise_stack_to_non_prisoner. It is a weak
// (header-inline) method in the target, so it lives in a header of its own:
// the callers that add a stack (Party::add_member) get it inlined, and the
// translation units that keep their own copy of the bubble loop are unaffected.

#ifndef WBRE_PARTY_RAISE_H
#define WBRE_PARTY_RAISE_H

#include "party.h"

// Move a non-prisoner stack up past the prisoner stacks below it: while the
// stack underneath is a prisoner, the two swap.
// WBRE_WIP _ZN5Party27raise_stack_to_non_prisonerEi: codegen only; target keeps the bubble loop in [demoted seed=0xb04803050f6cf874: run #1 (small): return (i64) differs: target=0x1fffffffe1 vs ours=0xffffffffffffffe0]
// three callee-saved registers and interleaves the 32-byte swap field by field (174 vs 231 bytes), while
// GCC materialises the whole Party_stack temp and peels the loop; same guards, same swaps, same flag_288
inline void Party::raise_stack_to_non_prisoner(int stack)
{
    if ((stacks[stack].flags & 1) || stack <= 0)
    {
        flag_288 = 1;
        return;
    }
    for (int i = stack; i > 0; i--)
    {
        if (!(stacks[i - 1].flags & 1))
            break;
        Party_stack tmp = stacks[i];
        stacks[i] = stacks[i - 1];
        stacks[i - 1] = tmp;
    }
    flag_288 = 1;
}

#endif // WBRE_PARTY_RAISE_H