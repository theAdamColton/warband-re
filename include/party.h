// Reconstructed Party class (the campaign-map party). Members are named at
// their absolute offsets from the object start; pads stand in for the rest
// (the vtable, the rglString members and the rglString array the destructor
// touches, and other data the reconstructed out-of-line methods do not read).
// The offset layout is pinned from the method disassembly.
//
// Only the members the reconstructed methods actually use are named; everything
// else is opaque padding, so the class stays a strict superset of the layout
// game.h relied on (attached_parties at 0x290, total size 0x5e10).

#ifndef WBRE_PARTY_H
#define WBRE_PARTY_H

#include "../src/rgl/rgl_vec.h" // rglVec2

#include <vector>

// A quad/polygon referenced by set_move_mode_point(const rglVec2 &, rglQuad *):
// only the int id at offset 0x8 is read (compared against move_point_kind).
struct rglQuad
{
    char pad_0[8]; // 0x00
    int id;        // 0x08
};

// One entry of the party's stack array (Party::stacks); 0x20 bytes. Offset 0x18
// is a float (the stack copy/shuffle moves it with an SSE scalar load).
struct Party_stack
{
    int cur;   // 0x00
    int troop; // 0x04 troop-kind index into the global troop table
    int flags; // 0x08 low byte carries the hero/test bits; also read as int &1
    int f0c;   // 0x0c
    int cap;   // 0x10
    int f14;   // 0x14
    float f18; // 0x18
    int f1c;   // 0x1c
};

class Party
{
  public:
    // Out-of-line (global) methods reconstructed in src/game/party.cpp.
    void process_ai_path();
    float get_visibility() const;
    void set_move_mode_hold();
    float get_speed();
    int count_members(int stack) const;
    void update_speed_multiplier();
    void terminate_party();
    int get_stack_with_member_rank(int member, int stack);
    void leave_battle();
    void check_sanity();
    float seeing_range();
    int can_hide();
    int troop_get_upgrade_xp(int troop) const;
    int get_limit_prisoner_members() const;
    int get_limit_companion_members() const;
    void replace_stacks_with_shifting_down(int from, int to);
    void sort_heroes();
    void set_move_mode_point(const rglVec2 &p);
    void set_move_mode_point(const rglVec2 &p, rglQuad *q);
    void raise_stack_to_non_prisoner(int stack);

    // Party methods referenced by the above but reconstructed elsewhere (or
    // left undefined): declared so the call sites compile and emit the real
    // out-of-line symbol.
    int get_skill_level(int skill) const;
    int count_members_in_stack(int stack, int kind) const;
    ~Party();

    // Data members (public: script.cpp and other methods reach attached_parties;
    // access specifiers do not change layout or codegen). Offsets are absolute
    // from the object start.
    char pad_0[0xc];             // 0x0000 vtable + pad
    int id;                      // 0x000c
    char pad_c[0x230 - 0x10];    // 0x0010..0x0230 rglString members, pads
    int visibility;              // 0x0230
    int f234;                    // 0x0234
    char pad_238[0x258 - 0x238]; // 0x0238..0x0258
    union
    { // 0x0258
        unsigned int flags_u32;
        struct
        {
            char b0;
            unsigned char b1; // offset 0x259: flag-tested
            char b2;
            char b3;
        };
    } flags;
    char pad_25c[0x260 - 0x25c];       // 0x025c..0x0260
    Party_stack *stacks;               // 0x0260 heap array of num_stacks entries
    char pad_268[0x278 - 0x268];       // 0x0268..0x0278
    int num_stacks;                    // 0x0278
    char pad_27c[0x284 - 0x27c];       // 0x027c..0x0284
    float speed;                       // 0x0284
    char flag_288;                     // 0x0288
    char pad_289[0x290 - 0x289];       // 0x0289..0x0290
    std::vector<int> attached_parties; // 0x0290
    int f2a8;                          // 0x02a8
    char flag_2ac;                     // 0x02ac
    char pad_2ad[0x5360 - 0x2ad];      // 0x02ad..0x5360
    void *m5360;                       // 0x5360
    char pad_5368[0x5370 - 0x5368];    // 0x5368..0x5370
    int move_point_reset;              // 0x5370
    int move_point_kind;               // 0x5374
    int move_point_valid;              // 0x5378
    char pad_537c[0x5388 - 0x537c];    // 0x537c..0x5388
    int move_mode;                     // 0x5388
    rglVec2 move_point;                // 0x538c
    char pad_5394[0x5398 - 0x5394];    // 0x5394..0x5398
    rglQuad *move_quad;                // 0x5398
    char pad_53a0[0x53b8 - 0x53a0];    // 0x53a0..0x53b8
    void *m53b8;                       // 0x53b8
    char pad_53c0[0x53d8 - 0x53c0];    // 0x53c0..0x53d8
    void *m53d8;                       // 0x53d8
    char pad_53e0[0x5410 - 0x53e0];    // 0x53e0..0x5410
    void *m5410;                       // 0x5410
    char pad_tail[0x5e10 - 0x5418];    // end at 0x5e10
};

#endif // WBRE_PARTY_H
