// Reconstructed campaign-map state: Game and its parties. The Party class
// lives in party.h (a superset of the minimal stub that used to sit here);
// game.h keeps the parts the script interpreter and the party methods need.

#ifndef WBRE_GAME_H
#define WBRE_GAME_H

#include "../src/rgl/rgl_string.h"
#include "basic_game.h"
#include "party.h"
#include "rgl_containers.h"

#include <vector>

// One entry of the global troop/skill table (Game::troop_kinds); 0x1070 bytes.
// Named fields at their absolute offsets; the rest is opaque padding.
struct Troop_kind
{
    char pad_0[0x268];
    unsigned long long flags; // 0x268 troop flags (0x10 hero)
    char pad_a[0x290 - 0x270];
    int strength; // 0x290
    char pad_294[0x29c - 0x294];
    int f29c; // 0x29c
    int f2a0; // 0x2a0
    char pad_c[0x2d8 - 0x2a4];
    float health; // 0x2d8 hero hit points (percent)
    char pad_2dc[0x2e8 - 0x2dc];
    int level; // 0x2e8
    char pad_d[0x1070 - 0x2ec];
};

// A battle / map event; 0x130 bytes. Only terminate() is referenced (by
// Party::leave_battle); the rest of the layout is unneeded for the code here.
class Map_event
{
  public:
    void terminate();

  private:
    char pad_0[0x130];
};

class Game
{
  public:
    // Runs a game script command; the script writes its result back through
    // basic_game's scratch register, which the caller reads back. Declared,
    // defined out of line elsewhere.
    bool run_game_script(int command, int a, int b);
    // Removes a party from the campaign (by its id); defined out of line.
    void detach_party(int id);

    // Clear the wounded count of every hero stack in a party.
    // WBRE_WIP _ZN4Game22process_wounded_heroesEi: target calls rglHash_vector::is_valid's split-off lookup (0xebaf00, shared with other callers in its TU); standalone it is fully inlined
    void process_wounded_heroes(int party_no)
    {
        if (parties.is_valid(party_no))
        {
            Party &party = parties[party_no];
            for (int i = 0; i < party.num_stacks; i++)
            {
                Party_stack &stack = party.stacks[i];
                if ((troop_kinds[stack.troop].flags & 0x10) && stack.cap != 0)
                    stack.cap = 0;
            }
        }
    }

    // Wage of a troop: the game script's answer if it sets one,
    // otherwise level^2 / 20 + 25 (heroes are paid nothing).
    int get_troop_wage(int troop_no)
    {
        if (troop_no < 0)
            return 0;
        basic_game.scratch = 0;
        if (run_game_script(11, troop_no, main_party))
            return basic_game.scratch;
        const Troop_kind &troop = troop_kinds[troop_no];
        if (troop.flags & 0x10)
            return 0;
        return troop.level * troop.level / 20 + 25;
    }

    // Data members (public: script.cpp and the party methods reach them).
    // Offsets are absolute from the object start; access specifiers do not
    // change layout or codegen.
    char pad_0[0x738];
    int main_party; // 0x0738 the player's party id
    char pad_73c[0x74c - 0x73c];
    int player_troop; // 0x074c
    char pad_750[0x850 - 0x750];
    Map_event **events; // 0x0850 base of an 8-byte-stride array (leave_battle)
    char pad_858[0x870 - 0x858];
    rglHash_vector<Party> parties; // 0x0870
    char pad_14168[0x141a8 - 0x14168];
    Troop_kind *troop_kinds; // 0x141a8 base of the 0x1070-stride troop table
    char pad_141b0[0x194f4 - 0x141b0];
    int trace_scripts;           // 0x194f4 log runs of the script named trace_script_name
    rglString trace_script_name; // 0x194f8
    int trace_flags;             // 0x19590 low half of a traced script run's trace argument
};

extern Game *cur_game;

#endif // WBRE_GAME_H
