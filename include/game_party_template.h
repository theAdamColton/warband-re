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

// One element of the global party_templates table; 0x1c8 bytes. The name and
// data-text key strings, the party flags and the stack array used by
// party_add_template / create_party_from_template are reconstructed here.
struct Party_template_data
{
    rglString name;           // 0x00 untranslated party name (fallback for data_name)
    rglString data_name;      // 0x98 data-text key of the party name
    unsigned long long flags; // 0x130 copied into Party::flags
    int f138;                 // 0x138 copied into Party::f238
    int f13c;                 // 0x13c copied into Party::f214
    int f140;                 // 0x140 copied into Party::f218
    int count;                // 0x144 parties created from this template
    char pad_148[0x150 - 0x148];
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

// Creates a new party from party template template_no at position pos: takes a
// slot from the party hash vector's free list (adding a chunk when empty),
// inserts the id into the hash table, initialises the party, copies the
// template's name/flags, gives it a random facing, adds the six template
// stacks, attaches it to the scene and counts it on the template.
// WBRE_WIP _ZN4Game26create_party_from_templateE7rglVec2i: codegen only; identical free-list pop, [demoted seed=0xec95fd77b83f7721: run #7 (small): call #0 before fault differs: target=_ZN14rglHash_vectorI5PartyE13add_new_chunkEv((805308528,)) vs ours=]
// hash insert, random facing rotation and stack-count rounding; the target makes 14 operator[] calls
// where ours splits the facing/pos/hero-flag statements differently, plus block layout and store
// grouping differ (verified against the prior failing seed 0x9e3779b97f4a7c15 and fresh seeds)
inline int Game::create_party_from_template(rglVec2 pos, int template_no)
{
    if (parties.items.free_ids.empty())
        parties.add_new_chunk();
    int slot = parties.items.free_ids.back();
    parties.items.free_ids.pop_back();

    int party_id = parties.end_id;
    // The slot index is used unsigned for the chunk lookup (the target shifts
    // it logically, so a negative garbage slot still addresses a chunk).
    unsigned uslot = slot;
    Party &sp = parties.items.chunks[uslot >> 4][uslot & 15];
    sp.valid = 1;
    sp.id = party_id;

    int h = party_id % 10007;
    while (parties.hash_table[h].id != -1)
        h = (h + 79) % 10007;
    parties.hash_table[h].index = slot;
    parties.hash_table[h].id = party_id;
    parties.items.num++;
    parties.end_id = party_id + 1;

    Party_template_data *tmpl = party_templates + template_no;
    parties[party_id].init();
    parties[party_id].f234 = template_no;
    parties[party_id].map_pos_x = pos.x;
    parties[party_id].map_pos_y = pos.y;
    vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
    int r = (vc_rand_seed >> 16) & 0x7fff;
    parties[party_id].f158 = 1.0f;
    parties[party_id].f15c = 0.0f;
    float x = (float)r / 15817.0f;
    x += x;
    x *= 3.14159274f;
    float s, c;
    sincosf(x, &s, &c);
    float a = parties[party_id].f158;
    float b = parties[party_id].f15c;
    parties[party_id].f15c = s * a + c * b;
    parties[party_id].f158 = a * c - b * s;

    const rglString *name = language_manager.get_data_text(tmpl->data_name);
    if (!name)
        name = &tmpl->name;
    parties[party_id].str_10 = *name;
    parties[party_id].f_a8 = 1;
    parties[party_id].str_b0 = tmpl->data_name;
    parties[party_id].flags = tmpl->flags;
    parties[party_id].f238 = tmpl->f138;
    parties[party_id].f214 = tmpl->f13c;
    parties[party_id].f218 = tmpl->f140;
    parties[party_id].f2c4 = 2;
    parties[party_id].f2cc = pos.x;
    parties[party_id].f2d0 = pos.y;
    Party *pp = &parties[party_id];
    for (int i = 0; i < 6; i++)
    {
        int troop = tmpl->stacks[i].troop;
        if (troop >= 0)
        {
            vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
            r = (vc_rand_seed >> 16) & 0x7fff;
            int lo = field_14458;
            int hi = field_1445c;
            float fx = ((float)(r % 0x3dc9) / 15817.0f) * (float)(hi - lo) + (float)lo;
            fx *= 0.01f;
            fx *= (float)(tmpl->stacks[i].max - tmpl->stacks[i].min);
            float fl = floorf(fx);
            float diff = fx - fl;
            // The target rounds up when the fractional part exceeds 0.5, and
            // its ucomiss/adc sequence also rounds up on an unordered
            // (NaN) comparison.
            int count = (int)fl + tmpl->stacks[i].min + ((0.5f < diff) || (diff != diff));
            if (count > 0)
                pp->add_member(troop, count, tmpl->stacks[i].flags & 1, 0, false);
        }
    }
    add_party_to_scene(party_id);
    tmpl->count++;
    return party_id;
}

#endif // WBRE_GAME_PARTY_TEMPLATE_H
