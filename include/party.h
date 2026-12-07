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
#include "rgl_random.h"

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

// The heap block the party owns at 0x53d8 (and copies to 0x53e0). The target
// frees it as part of the party's own destruction - the compiler emits an
// operator delete on it right where the members are torn down - so it lives
// here in an owning wrapper rather than as a bare void*.
struct Party_owned_block
{
    void *p; // 0x00 the block itself
    ~Party_owned_block()
    {
        if (p)
            operator delete(p);
    }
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
    // Renaming marks the party as renamed (0xa8).
    void set_name(const rglString &name)
    {
        str_10 = name;
        f_a8 = 1;
    }
    int get_limit_companion_members() const;
    void replace_stacks_with_shifting_down(int from, int to);
    void sort_heroes();
    void set_move_mode_point(const rglVec2 &p);
    void set_move_mode_point(const rglVec2 &p, rglQuad *q);
    void set_move_mode_formation(const int &party_no);
    void set_move_mode_party(const int &party_no);
    // Walks the manifold's face graph from the party's quad toward `param`,
    // storing the resulting path in ai_path/path_point and resetting the walk
    // index. Returns whether a path was actually found.
    bool compute_path(int param, rglVec2 dest);
    // Advances the party along its AI move: picks the destination and target
    // quad from move_mode, recomputes the path when the quad changes, then
    // walks as far as the line-of-sight check allows.
    void do_ai_move();
    void start_up();
    void raise_stack_to_non_prisoner(int stack);
    void update_behavior();
    // Collects the ids of the parties this one can currently see (within its
    // seeing range and passing the visibility/faction filters) into
    // party_ids, at most max_party_ids of them; num_party_ids receives the
    // count written.
    void get_visible_parties(int *party_ids, int const &max_party_ids, int &num_party_ids);

    // Index of the stack holding the given troop and prisoner kind, or the
    // party size (append position) when none does. With require_space, only
    // returns a position while the party is below its member limit.
    int get_insertion_pos_for_member(int troop, int kind, bool require_space);

    int add_member(int troop, int count, int kind, int wounded, bool no_limit);
    int force_add_member(int troop, int count, int kind, int wounded);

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

    // WBRE_EQUIV _ZN5Party19add_particle_systemEi: target inlines emplace_back and calls the rvalue _M_emplace_back_aux<int> slow path; gate's -fkeep-inline-functions keeps the const& instantiation [demoted seed=0x1e7c8fa764fb26e2: run #39 (cret#2=1): written pages differ: target_only=[] ours_only=['0x7cb80000']]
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

    // Party methods referenced by the above but reconstructed elsewhere (or
    // left undefined): declared so the call sites compile and emit the real
    // out-of-line symbol.
    int get_skill_level(int skill) const;
    int count_members_in_stack(int stack, int kind) const;

    ~Party() {}

    // WBRE_EQUIV _ZN5Party18_rgl_construct_objEv: codegen only; target keeps the field stores in a different schedule and CSEs the float constants differently
    void _rgl_construct_obj()
    {
        visibility = -1;
        f234 = 0;
        map_entity = 0;
        f238 = 0;
        map_pos_x = 0.0f;
        f214 = -1;
        map_pos_y = 0.0f;
        f218 = 0;
        f2c4 = 0;
        map_pos_z = 0.0f;
        behavior = 0;
        f350 = 0.0f;
        f308 = 0;
        f354 = 0.0f;
        f208 = 0.15f;
        f348 = 0.0f;
        flags = 0;
        f34c = 0.0f;
        f5358 = 0;
        field_31c = 0;
        f535c = 0;
        f2c0 = 0.0f;
        cur_quad = 0;
        f2cc = 0.0f;
        num_stacks = 0;
        f2d0 = 0.0f;
        f280 = 0.0f;
        speed = 1.0f;
        f228 = 0.0f;
        f224 = 0.7f;
        f22c = 0.0f;
        f53e0 = m53d8.p;
        f158 = 1.0f;
        f160 = 0.1f;
        f15c = 0.0f;
        move_mode = 0;
        f164 = 0.0f;
        attached_parties.clear();
        f168 = 0.0f;
        f244 = 0.0f;
        move_point_reset = 0;
        f248 = 0.0f;
        move_point_kind = -1;
        f24c = 0.0f;
        f250 = 0.0f;
        move_point_valid = 0;
        f254 = 1.0f;
        f537c = 0;
        f2d4 = 10.0f;
        f20c = -1000.0f;
        f210 = 0;
        formation_pos.x = -100000.0f;
        formation_pos.y = -1000000.0f;
        flag_288 = 1;
        flag_289 = 1;
        f_a8 = 0;
        flag_2ac = 0;
        f2a8 = -1;
        f5428 = 0;
        f23c = 0;
        f240 = 0;
        f340 = 1.0f;
        f27c = 0;
        f344 = 1.0f;
        f21c = -1;
        f53f0 = 0;
        f53f8 = 0;
        f5400 = 0;
        f5408 = 0;
        int r1 = vc_rand() % 15817;
        int r2 = vc_rand() % 15817;
        int r3 = vc_rand() % 15817;
        int r4 = vc_rand() % 15817;
        f53c0 = ((float)r1 / 15817.0f + (float)r2 / 15817.0f) * 0.7f + 0.5f;
        f314 = ((float)r3 / 15817.0f - 0.5f) * 2.0f;
        f318 = ((float)r4 / 15817.0f - 0.5f) * 2.0f;
    }

    // WBRE_EQUIV _ZN5Party4initEv: codegen only; same body as _rgl_construct_obj with target-specific store scheduling and constant CSE
    // Out of line at the call site: Game::create_party_from_template keeps the
    // target's call to init() instead of inlining the body.
    __attribute__((noinline)) void init()
    {
        visibility = -1;
        f234 = 0;
        map_entity = 0;
        f238 = 0;
        map_pos_x = 0.0f;
        f214 = -1;
        map_pos_y = 0.0f;
        f218 = 0;
        f2c4 = 0;
        map_pos_z = 0.0f;
        behavior = 0;
        f350 = 0.0f;
        f308 = 0;
        f354 = 0.0f;
        f208 = 0.15f;
        f348 = 0.0f;
        flags = 0;
        f34c = 0.0f;
        f5358 = 0;
        field_31c = 0;
        f535c = 0;
        f2c0 = 0.0f;
        cur_quad = 0;
        f2cc = 0.0f;
        num_stacks = 0;
        f2d0 = 0.0f;
        f280 = 0.0f;
        speed = 1.0f;
        f228 = 0.0f;
        f224 = 0.7f;
        f22c = 0.0f;
        f53e0 = m53d8.p;
        f158 = 1.0f;
        f160 = 0.1f;
        f15c = 0.0f;
        move_mode = 0;
        f164 = 0.0f;
        attached_parties.clear();
        f168 = 0.0f;
        f244 = 0.0f;
        move_point_reset = 0;
        f248 = 0.0f;
        move_point_kind = -1;
        f24c = 0.0f;
        f250 = 0.0f;
        move_point_valid = 0;
        f254 = 1.0f;
        f537c = 0;
        f2d4 = 10.0f;
        f20c = -1000.0f;
        f210 = 0;
        formation_pos.x = -100000.0f;
        formation_pos.y = -1000000.0f;
        flag_288 = 1;
        flag_289 = 1;
        f_a8 = 0;
        flag_2ac = 0;
        f2a8 = -1;
        f5428 = 0;
        f23c = 0;
        f240 = 0;
        f340 = 1.0f;
        f27c = 0;
        f344 = 1.0f;
        f21c = -1;
        f53f0 = 0;
        f53f8 = 0;
        f5400 = 0;
        f5408 = 0;
        int r1 = vc_rand() % 15817;
        int r2 = vc_rand() % 15817;
        int r3 = vc_rand() % 15817;
        int r4 = vc_rand() % 15817;
        f53c0 = ((float)r1 / 15817.0f + (float)r2 / 15817.0f) * 0.7f + 0.5f;
        f314 = ((float)r3 / 15817.0f - 0.5f) * 2.0f;
        f318 = ((float)r4 / 15817.0f - 0.5f) * 2.0f;
    }

    // Data members (public: script.cpp and other methods reach attached_parties;
    // access specifiers do not change layout or codegen). Offsets are absolute
    // from the object start.
    int valid;                         // 0x0008 slot in use (rglHash_vector)
    int id;                            // 0x000c
    rglString str_10;                  // 0x0010
    char f_a8;                         // 0x00a8
    char pad_a9[0xb0 - 0xa9];          // 0x00a9
    rglString str_b0;                  // 0x00b0
    float map_pos_x;                   // 0x0148 position on the campaign map
    float map_pos_y;                   // 0x014c
    float map_pos_z;                   // 0x0150
    char pad_154[0x158 - 0x154];       // 0x0154
    float f158;                        // 0x0158
    float f15c;                        // 0x015c
    float f160;                        // 0x0160
    float f164;                        // 0x0164
    float f168;                        // 0x0168
    char pad_16c[0x170 - 0x16c];       // 0x016c
    rglString str_170;                 // 0x0170
    float f208;                        // 0x0208
    float f20c;                        // 0x020c
    int f210;                          // 0x0210
    int f214;                          // 0x0214
    int f218;                          // 0x0218
    int f21c;                          // 0x021c
    char pad_220[0x224 - 0x220];       // 0x0220
    float f224;                        // 0x0224
    float f228;                        // 0x0228
    float f22c;                        // 0x022c
    int visibility;                    // 0x0230
    int f234;                          // 0x0234
    int f238;                          // 0x0238
    int f23c;                          // 0x023c
    int f240;                          // 0x0240
    float f244;                        // 0x0244
    float f248;                        // 0x0248
    float f24c;                        // 0x024c
    float f250;                        // 0x0250
    float f254;                        // 0x0254
    unsigned long long flags;          // 0x0258 party flags (0x100 terminated, 0x400 kept when empty)
    std::vector<Party_stack> stacks;   // 0x0260 stack storage (>= 32 entries)
    int num_stacks;                    // 0x0278 number of used stacks
    int f27c;                          // 0x027c
    float f280;                        // 0x0280
    float speed;                       // 0x0284
    char flag_288;                     // 0x0288
    char flag_289;                     // 0x0289
    char pad_28a[0x290 - 0x28a];       // 0x028a..0x0290
    std::vector<int> attached_parties; // 0x0290
    int f2a8;                          // 0x02a8
    char flag_2ac;                     // 0x02ac
    char pad_2ad[0x2c0 - 0x2ad];       // 0x02ad..0x02c0
    float f2c0;                        // 0x02c0
    int f2c4;                          // 0x02c4
    char pad_2c8[0x2cc - 0x2c8];       // 0x02c8
    float f2cc;                        // 0x02cc
    float f2d0;                        // 0x02d0
    float f2d4;                        // 0x02d4
    char flag_2d8;                     // 0x02d8 cleared by start_up
    char pad_2d9[0x300 - 0x2d9];       // 0x02d9..0x0300
    int behavior;                      // 0x0300 AI behaviour selector
    int behavior_target;               // 0x0304 target party / map-event id
    int f308;                          // 0x0308
    rglVec2 behavior_point;            // 0x030c move-to point
    float f314;                        // 0x0314
    float f318;                        // 0x0318
    int field_31c;                     // 0x031c cleared after every update
    char pad_320[0x340 - 0x320];       // 0x0320..0x0340
    float f340;                        // 0x0340
    float f344;                        // 0x0344
    float f348;                        // 0x0348
    float f34c;                        // 0x034c
    float f350;                        // 0x0350
    float f354;                        // 0x0354
    int ai_path[0x400];                // 0x0358..0x1358 face-path buffer (int* for get_path_bwn_faces)
    rglVec3 path_point[0x400];         // 0x1358..0x5358 AI path points (rglVec3* for get_path_bwn_faces)
    int f5358;                         // 0x5358
    int f535c;                         // 0x535c
    rglQuad *cur_quad;                 // 0x5360 map quad the party is on
    int f5368;                         // 0x5368 terrain type of the party's quad (start_up)
    float f536c;                       // 0x536c 5.0 set by start_up
    int move_point_reset;              // 0x5370
    int move_point_kind;               // 0x5374
    int move_point_valid;              // 0x5378
    int f537c;                         // 0x537c
    rglVec2 formation_pos;             // 0x5380 last seen position of the formation target
    int move_mode;                     // 0x5388
    rglVec2 move_point;                // 0x538c
    char pad_5394[0x5398 - 0x5394];    // 0x5394..0x5398
    rglQuad *move_quad;                // 0x5398
    int move_target;                   // 0x53a0 party the formation follows
    char pad_53a4[0x53b8 - 0x53a4];    // 0x53a4..0x53b8
    rglStrategic_entity *map_entity;   // 0x53b8 the party's entity in the map scene
    float f53c0;                       // 0x53c0
    rglVec3 f53c4;                     // 0x53c4 copy of the map position (x, y, z) set by start_up
    char pad_53d4[0x53d8 - 0x53d4];    // 0x53d4..0x53d8
    Party_owned_block m53d8;           // 0x53d8 owned block
    void *f53e0;                       // 0x53e0
    char pad_53e8[0x53f0 - 0x53e8];    // 0x53e8
    unsigned long long f53f0;          // 0x53f0
    unsigned long long f53f8;          // 0x53f8
    unsigned long long f5400;          // 0x5400
    unsigned long long f5408;          // 0x5408
    std::vector<int> m5410;            // 0x5410 particle-system tags
    char f5428;                        // 0x5428
    char pad_5429[0x5470 - 0x5429];    // 0x5429..0x5470
    rglString str_array[16];           // 0x5470 (16 * 0x98 = 0x980, ends at 0x5DF0)
    char pad_5df0[0x5df8 - 0x5df0];
    int f5df8; // 0x5df8 rgl_cur_msec timer type of f5e00
    char pad_5dfc[0x5e00 - 0x5dfc];
    unsigned long f5e00;            // 0x5e00 timestamp (script-set via opcode 1644)
    int f5e08;                      // 0x5e08 int& for get_path_bwn_faces
    char pad_5e0c[0x5e10 - 0x5e0c]; // end at 0x5e10
};

#endif // WBRE_PARTY_H
