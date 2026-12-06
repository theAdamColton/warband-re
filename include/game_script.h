// Inline body of Game::run_game_script. It lives apart from game.h because
// most translation units call the out-of-line copy; the ones that inline it
// (agent.cpp) include this header.
//
// Compiled on its own, this header also emits game.h's inline helpers with
// run_game_script inlined into them; the original copies of those come from
// a large translation unit where GCC had stopped inlining and call it out of
// line (they MATCH through game.h itself).
// WBRE_EQUIV _ZN4Game14get_troop_wageEi: run_game_script is inlined here; the original copy calls it
// WBRE_EQUIV _ZN4Game17add_gold_to_troopEii: run_game_script is inlined here; the original copy calls it
// WBRE_EQUIV _ZN4Game19get_troop_join_costEi: run_game_script is inlined here; the original copy calls it
// WBRE_EQUIV _ZN4Game21troop_get_skill_levelERKiS1_b: run_game_script is inlined here; the original copy calls it
// WBRE_EQUIV _ZN4Game16get_money_stringEi: run_game_script is inlined here; the original copy calls it

#ifndef WBRE_GAME_SCRIPT_H
#define WBRE_GAME_SCRIPT_H

#include "game.h"
#include "script.h"

// Runs the module script registered for game hook `command` with the two
// parameters a and b; false when the hook has no script or the script fails.
// The run is traced when script tracing names this hook's script.
inline bool Game::run_game_script(int command, int a, int b)
{
    long long params[16];
    params[0] = a;
    params[1] = b;
    int trace = trace_scripts && script_manager.scripts[command].name.same_as(trace_script_name)
                    ? (command << 16) | trace_flags
                    : -1;
    int num_params = 2;
    if (script_manager.game_scripts[command] < 0)
        return false;
    return script_manager.scripts[script_manager.game_scripts[command]].statement_block.run_aux(
        0x200000, 0, num_params, params, trace);
}

// Same, but passing six script parameters to the hook's script.
inline bool Game::run_game_script_6_vals(int command, int a, int b, int c, int d, int e, int f)
{
    long long params[16];
    params[0] = a;
    params[1] = b;
    params[2] = c;
    params[3] = d;
    params[4] = e;
    params[5] = f;
    int trace = trace_scripts && script_manager.scripts[command].name.same_as(trace_script_name)
                    ? (command << 16) | trace_flags
                    : -1;
    int num_params = 6;
    if (script_manager.game_scripts[command] < 0)
        return false;
    return script_manager.scripts[script_manager.game_scripts[command]].statement_block.run_aux(
        0x200000, 0, num_params, params, trace);
}

#endif
