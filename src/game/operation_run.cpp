// Operation::run (0x102b050): sharded per-opcode switch harness.
//
// Individual opcodes live in src/game/ops/ops_*.inc so workers can implement
// cases in parallel without merge conflicts. gate.py verifies every implemented
// opcode via Unicorn (equiv.py --opcode <N>); in libwbre.so (-fPIC), any
// unimplemented opcode falls through to the original Operation::run trampoline
// so live e2e smoke works at any partial completion level.

#include "../../include/basic_game.h"
#include "../../include/game.h"
#include "../../include/game_screen.h"
#include "../../include/mission.h"
#include "../../include/multiplayer_data.h"
#include "../../include/presentation_window.h"
#include "../../include/rgl_window_manager.h"
#include "../../include/script.h"

#include "../../include/conversation_manager.h"
#include "../rgl/rgl_keys.h"
#include "../rgl/rgl_gl_common.h"

extern int script_error_flag;                                            // 0x44df094
extern int num_script_errors;                                            // 0x44df098
extern int rgl_full_mode_activated;                                      // 0x19dccf0
extern int rgl_full_mode_activated7;                                     // 0x40f5b2c
extern "C" void _ZN4Game16add_xp_as_rewardEi(Game *, int);               // 0x105d1d0
extern "C" void _ZN7Mission18add_reinforcementsEii(Mission *, int, int); // 0x105c6f0
extern Conversation_manager conversation_man;                            // 0x2106560

#ifdef __PIC__
extern "C" void *wbre_orig_operation_run;
#endif

// WBRE_EQUIV _ZN9Operation3runEPxRKiRi: sharded per-opcode switch verified by gate.py per implemented opcode
bool Operation::run(long long *local_variables, const int &context, int &error)
{
    num_script_errors = 0;
    int raw_op = opcode;
    current_opcode = raw_op;
    int this_or_next = raw_op & 0x40000000;
    if (script_error_flag != 0)
    {
        if (!this_or_next)
            script_error_flag = 0;
        return true;
    }

    int op = raw_op & 0x0fffffff;
    long long vals[16];
    int param_types[16];
    vals[0] = 0;
    vals[1] = 0;
    vals[2] = 0;
    vals[3] = 0;
    vals[4] = 0;
    for (int i = 0; i < num_params; ++i)
        vals[i] = evaluate_param(local_variables, i, param_types[i]);

    bool res = true;
    (void)context;
    (void)param_types;
    switch (op)
    {
#include "ops/ops_core.inc"
#include "ops/ops_slots.inc"
#include "ops/ops_math_pos.inc"
#include "ops/ops_ui_scene.inc"
#include "ops/ops_party.inc"
#include "ops/ops_troop_item.inc"
#include "ops/ops_agent_mission.inc"
#include "ops/ops_str_game.inc"
#include "ops/ops_misc.inc"
    default:
#ifdef __PIC__
        if (wbre_orig_operation_run)
            return reinterpret_cast<bool (*)(Operation *, long long *, const int &, int &)>(
                wbre_orig_operation_run)(this, local_variables, context, error);
#endif
        break;
    }

    if (raw_op < 0)
        res = !res;
    if (res)
    {
        if (this_or_next)
            script_error_flag = 1;
        error = num_script_errors;
        return true;
    }
    error = num_script_errors;
    return this_or_next != 0;
}
