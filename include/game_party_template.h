// Inline definition of Game::party_add_template. It lives in its own header so
// that including it (from a party translation unit) does not change the code
// generated for every other game.h user.

#ifndef WBRE_GAME_PARTY_TEMPLATE_H
#define WBRE_GAME_PARTY_TEMPLATE_H

#include "game.h"

#include "party.h"
#include "rgl_containers.h"
#include "rgl_random.h"

#include <math.h>

// One party-template stack entry: the troop and its member-count range, plus
// the kind flags (bit 0 flips the prisoner/wounded sense of the caller's
// argument). Sixteen bytes per entry.
struct Party_template_stack
{
    int troop; // 0x00 negative: empty slot
    int min;   // 0x04
    int max;   // 0x08
    int flags; // 0x0c bit 0
};

// One element of the global party_templates table; 0x1c8 bytes. Only the
// stack array used by party_add_template is reconstructed here.
struct Party_template_data
{
    char pad_0[0x150];
    Party_template_stack stacks[6]; // 0x150
    char pad_1b0[0x1c8 - 0x1b0];
};

extern Party_template_data *party_templates;

// WBRE_EQUIV _ZN4Game18party_add_templateEiii: codegen only; GCC assigns the template index to a different register in the prologue and strength-reduces the six-stack loop to an end pointer instead of an indexed counter
inline void Game::party_add_template(int party_no, int template_no, int param_3)
{
    int *range = (int *)((char *)this + 0x14458);
    Party &party = parties[party_no];
    Party_template_data *templates = party_templates;
    long offset = (long)template_no * 0x1c8;
    int *pi = (int *)((char *)templates + 0x150 + offset);
    int i = 0;
    do
    {
        int troop = pi[0];
        if (troop >= 0)
        {
            vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
            int r = (vc_rand_seed >> 0x10) & 0x7fff;
            int min = templates[template_no].stacks[i].min;
            int max = templates[template_no].stacks[i].max;
            float x = ((float)(range[1] - range[0]) * ((float)(r % 0x3dc9) / 15817.0f) + (float)range[0]) *
                      0.01f * (float)(max - min);
            float frac = floorf(x);
            float diff = x - frac;
            // The target rounds up when the fractional part exceeds 0.5, and
            // its ucomiss/adc sequence also rounds up on an unordered (NaN)
            // comparison.
            int count = (int)frac + min + ((0.5f < diff) || (diff != diff));
            if (count > 0)
            {
                bool wounded = (pi[3] & 1) ? (param_3 == 0) : (param_3 != 0);
                party.add_member(troop, count, wounded, 0, false);
            }
        }
        i++;
        pi += 4;
    } while (i != 6);
}

#endif // WBRE_GAME_PARTY_TEMPLATE_H
