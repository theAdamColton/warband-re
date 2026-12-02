// Reconstructed campaign-map state: Game and its parties. The Party class
// lives in party.h (a superset of the minimal stub that used to sit here);
// game.h keeps the parts the script interpreter and the party methods need.

#ifndef WBRE_GAME_H
#define WBRE_GAME_H

#include "../src/rgl/rgl_string.h"
#include "achievement_manager.h"
#include "basic_game.h"
#include "game_sounds.h"
#include "language_manager.h"
#include "party.h"
#include "rgl_containers.h"
#include "rgl_window_manager.h"

#include <vector>

// One entry of the global troop/skill table (Game::troop_kinds); 0x1070 bytes.
// Named fields at their absolute offsets; the rest is opaque padding.
struct Troop_kind
{
    char pad_0[0x268];
    unsigned long long flags; // 0x268 troop flags (0x10 hero)
    char pad_270[0x288 - 0x270];
    int upgrade_troop; // 0x288 nonzero: the troop can upgrade
    char pad_28c[0x290 - 0x28c];
    int strength;   // 0x290
    int f294;       // 0x294
    int f298;       // 0x298
    int f29c;       // 0x29c
    int f2a0[6];    // 0x2a0 (24 bytes)
    float f2b8[7];  // 0x2b8 (28 bytes)
    int experience; // 0x2d4 hero experience
    float health;   // 0x2d8 hero hit points (percent)
    int f2dc;       // 0x2dc
    int f2e0;       // 0x2e0
    int f2e4;       // 0x2e4
    int level;      // 0x2e8
    char pad_2ec[0x5f0 - 0x2ec];
    unsigned int gold; // 0x5f0
    char pad_5f4[0x1070 - 0x5f4];
};

// A battle / map event; 0x130 bytes.
class Map_event
{
  public:
    virtual ~Map_event() {}
    void terminate();

  private:
    char pad_8[0x18 - 0x8]; // 0x08
    rglString m_18;         // 0x18
    char pad_b0[0x130 - 0xb0];
};

int rgl_snprintf(char *buf, unsigned long size, const char *fmt, ...);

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

    // Gold amount as display text.
    rglString get_money_string(int amount);

    // Take gold from a troop (never below zero); the player is told what was lost.
    void remove_gold_from_troop(int amount, int troop_no)
    {
        Troop_kind &troop = troop_kinds[troop_no];
        int gold = troop.gold - amount;
        if (gold < 0)
            gold = 0;
        troop.gold = gold;
        if (troop_no == 0 && report_gold && amount != 0)
        {
            char buf[512];
            rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_you_lost_value")).char_p(),
                         get_money_string(amount).char_p());
            rgl_window_manager.post_message_line(rglString(buf), -1, false);
            rglSound_properties props;
            game_sounds.play_sound_code(9, &props, 0);
        }
    }

    // Give gold to a troop (never below zero). For troop 0 (the player),
    // report the gain, run game script 49, and if it leaves reg0 at zero,
    // unlock achievement 49 once the troop holds 100000 gold or more.
    void add_gold_to_troop(int amount, int troop_no)
    {
        Troop_kind &troop = troop_kinds[troop_no];
        int gold = troop.gold + amount;
        if (gold < 0)
            gold = 0;
        troop.gold = gold;
        if (troop_no == 0)
        {
            if (report_gold && amount != 0)
            {
                char buf[512];
                rgl_snprintf(buf, sizeof buf,
                             language_manager.get_text(rglString("ui_you_got_value")).char_p(),
                             get_money_string(amount).char_p());
                rgl_window_manager.post_message_line(rglString(buf), -1, false);
                rglSound_properties props;
                game_sounds.play_sound_code(10, &props, 0);
            }
            run_game_script(49, 0, 0);
            if ((int)basic_game.registers[0] == 0 && troop_kinds[troop_no].gold >= 100000)
                achievement_manager.unlock_achievement(49);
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
    char pad_750[0x818 - 0x750];
    long conv_begin; // 0x0818
    long conv_end;   // 0x0820
    char pad_828[0x850 - 0x828];
    Map_event **events; // 0x0850 base of an 8-byte-stride array (leave_battle)
    char pad_858[0x870 - 0x858];
    rglHash_vector<Party> parties; // 0x0870
    char pad_14168[0x14174 - 0x14168];
    int field_14174; // 0x14174
    char pad_14178[0x141a8 - 0x14178];
    Troop_kind *troop_kinds; // 0x141a8 base of the 0x1070-stride troop table
    char pad_141b0[0x141c8 - 0x141b0];
    int conv_sentence_option; // 0x141c8
    char pad_141cc[0x141e0 - 0x141cc];
    int report_gold; // 0x141e0 nonzero: the player is told of gold lost
    char pad_141e4[0x194f4 - 0x141e4];
    int trace_scripts;                 // 0x194f4 log runs of the script named trace_script_name
    rglString trace_script_name;       // 0x194f8
    int trace_flags;                   // 0x19590 low half of a traced script run's trace argument
    char pad_19594[0x19634 - 0x19594]; // 0x19594
    int m_19634;                       // 0x19634
};

extern Game *cur_game;

#endif // WBRE_GAME_H
