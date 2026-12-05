#ifndef WBRE_META_MISSION_H
#define WBRE_META_MISSION_H

#include "game.h"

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
};

#endif