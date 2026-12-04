// Reconstructed Party class (the campaign-map party). Members are named at
// their absolute offsets from the object start; pads stand in for the rest.
// The offset layout is pinned from the method disassembly.

#ifndef WBRE_PARTY_H
#define WBRE_PARTY_H

#include "../src/rgl/rgl_game_object.h"
#include "../src/rgl/rgl_particle_system_manager.h"
#include "../src/rgl/rgl_strategic_entity.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_vec.h" // rglVec2

#include <vector>

class rglEntity;

#include "rgl_quad.h"

// One entry of the party's stack array (Party::stacks); 0x20 bytes. Offset 0x18
// is a float (the stack copy/shuffle moves it with an SSE scalar load).
struct Party_stack
{
    int cur;             // 0x00
    int troop;           // 0x04 troop-kind index into the global troop table
    int flags;           // 0x08 low byte carries the hero/test bits; also read as int &1
    int f0c;             // 0x0c
    int cap;             // 0x10 wounded members (at most cur)
    int num_upgradeable; // 0x14 members with enough experience to upgrade
    float xp;            // 0x18 experience toward the next upgrade
    int f1c;             // 0x1c
};

class Party : public rglGame_object
{
  public:
    // Out-of-line (global) methods reconstructed in src/game/party.cpp.
    void process_ai_path();
    float get_visibility() const;
    void set_move_mode_hold();
    float get_speed();
    int count_members(int kind) const;
    void update_speed_multiplier();
    void terminate_party();
    int get_stack_with_member_rank(int rank, int kind);
    void leave_battle();
    int check_sanity();
    float seeing_range();
    bool can_hide();
    int troop_get_upgrade_xp(int troop) const;
    void add_experience_to_stack(int stack_no, int xp);
    int get_limit_prisoner_members() const;
    int get_limit_companion_members() const;
    void replace_stacks_with_shifting_down(int from, int to);
    void sort_heroes();
    void set_move_mode_point(const rglVec2 &p);
    void set_move_mode_point(const rglVec2 &p, rglQuad *q);
    void set_move_mode_formation(const int &party_no);
    void set_move_mode_party(const int &party_no);
    void raise_stack_to_non_prisoner(int stack);
    void update_behavior();

    // Index of the stack holding the given troop and prisoner kind, or the
    // party size (append position) when none does. With require_space, only
    // returns a position while the party is below its member limit.
    // WBRE_EQUIV _ZN5Party28get_insertion_pos_for_memberEiib: codegen only; GCC picks different registers for the stack loops and splits the zero-stack limit path instead of sharing the subtraction
    int get_insertion_pos_for_member(int troop, int kind, bool require_space)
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

    // Remove stack index, shifting the following stacks down and shrinking the
    // stack vector back to at least 32 slots. Returns the removed stack. The
    // optional grid (a 32x32 int matrix) has its rows shifted the same way.
    Party_stack remove_stack(int index, int (*grid)[32][32])
    {
        Party_stack removed = stacks[index];
        int last = num_stacks - 1;
        for (int i = index; i < last; i++)
            stacks[i] = stacks[i + 1];
        stacks[last].troop = -1;
        stacks[last].cur = 0;
        stacks.resize(last >= 0x20 ? last : 0x20);
        num_stacks = last;
        flag_288 = 1;
        if (grid && index < 0x1f)
        {
            for (int i = index; i < num_stacks && i < 0x1f; i++)
            {
                for (int j = 0; j < 32; j++)
                    (*grid)[i][j] = (*grid)[i + 1][j];
            }
        }
        return removed;
    }

    // WBRE_EQUIV _ZN5Party19add_particle_systemEi: target inlines emplace_back and calls the rvalue _M_emplace_back_aux<int> slow path; gate's -fkeep-inline-functions keeps the const& instantiation
    void add_particle_system(int tag)
    {
        if (map_entity)
        {
            rglVec3 pos;
            rglParticle_system *ps =
                psys_manager.create_particle_system_instance(tag, (pos.x = 0, pos.y = 0, pos.z = 0, pos), 0);
            if (ps)
            {
                map_entity->add_particle_system(ps);
                m5410.push_back(tag);
            }
        }
    }

    virtual void _rgl_construct_obj();

    // Party methods referenced by the above but reconstructed elsewhere (or
    // left undefined): declared so the call sites compile and emit the real
    // out-of-line symbol.
    int get_skill_level(int skill) const;
    int count_members_in_stack(int stack, int kind) const;

    // Complementary (D1) destructor: the target also calls operator delete on
    // m5410, m53d8, and stacks; the compiler schedules those differently from
    // the member destructors in a way we cannot reproduce.
    // WBRE_WIP _ZN5PartyD1Ev: compiler scheduling of user-body vs implicit member destructors differs
    // WBRE_WIP _ZN5PartyD0Ev: side effect of D1
    // WBRE_WIP _ZN5PartyD2Ev: side effect of D1
    ~Party() {}

    // Data members (public: script.cpp and other methods reach attached_parties;
    // access specifiers do not change layout or codegen). Offsets are absolute
    // from the object start.
    int valid;                         // 0x0008 slot in use (rglHash_vector)
    int id;                            // 0x000c
    rglString str_10;                  // 0x0010
    char pad_a8[0xb0 - 0xa8];          // 0x00a8
    rglString str_b0;                  // 0x00b0
    float map_pos_x;                   // 0x0148 position on the campaign map
    float map_pos_y;                   // 0x014c
    float map_pos_z;                   // 0x0150
    char pad_154[0x170 - 0x154];       // 0x0154
    rglString str_170;                 // 0x0170
    char pad_208[0x230 - 0x208];       // 0x0208
    int visibility;                    // 0x0230
    int f234;                          // 0x0234
    char pad_238[0x258 - 0x238];       // 0x0238..0x0258
    unsigned long long flags;          // 0x0258 party flags (0x100 terminated, 0x400 kept when empty)
    std::vector<Party_stack> stacks;   // 0x0260 stack storage (>= 32 entries)
    int num_stacks;                    // 0x0278 number of used stacks
    char pad_27c[0x284 - 0x27c];       // 0x027c..0x0284
    float speed;                       // 0x0284
    char flag_288;                     // 0x0288
    char pad_289[0x290 - 0x289];       // 0x0289..0x0290
    std::vector<int> attached_parties; // 0x0290
    int f2a8;                          // 0x02a8
    char flag_2ac;                     // 0x02ac
    char pad_2ad[0x300 - 0x2ad];       // 0x02ad..0x0300
    int behavior;                      // 0x0300 AI behaviour selector
    int behavior_target;               // 0x0304 target party / map-event id
    char pad_308[0x30c - 0x308];       // 0x0308..0x030c
    rglVec2 behavior_point;            // 0x030c move-to point
    char pad_314[0x31c - 0x314];       // 0x0314..0x031c
    int field_31c;                     // 0x031c cleared after every update
    char pad_320[0x5360 - 0x320];      // 0x0320..0x5360
    rglQuad *cur_quad;                 // 0x5360 map quad the party is on
    char pad_5368[0x5370 - 0x5368];    // 0x5368..0x5370
    int move_point_reset;              // 0x5370
    int move_point_kind;               // 0x5374
    int move_point_valid;              // 0x5378
    char pad_537c[0x5380 - 0x537c];    // 0x537c..0x5380
    rglVec2 formation_pos;             // 0x5380 last seen position of the formation target
    int move_mode;                     // 0x5388
    rglVec2 move_point;                // 0x538c
    char pad_5394[0x5398 - 0x5394];    // 0x5394..0x5398
    rglQuad *move_quad;                // 0x5398
    int move_target;                   // 0x53a0 party the formation follows
    char pad_53a4[0x53b8 - 0x53a4];    // 0x53a4..0x53b8
    rglStrategic_entity *map_entity;   // 0x53b8 the party's entity in the map scene
    char pad_53c0[0x53d8 - 0x53c0];    // 0x53c0..0x53d8
    void *m53d8;                       // 0x53d8
    char pad_53e0[0x5410 - 0x53e0];    // 0x53e0..0x5410
    std::vector<int> m5410;            // 0x5410 particle-system tags
    char pad_5428[0x5470 - 0x5428];    // 0x5428..0x5470
    rglString str_array[16];           // 0x5470 (16 * 0x98 = 0x980, ends at 0x5DF0)
    char pad_tail[0x5e10 - 0x5df0];    // end at 0x5e10
};

#endif // WBRE_PARTY_H
