// Operation::run (0x102b050): sharded per-opcode switch harness.
//
// Individual opcodes live in src/game/ops/ops_*.inc so workers can implement
// cases in parallel without merge conflicts. gate.py verifies every implemented
// opcode via Unicorn (equiv.py --opcode <N>); in libwbre.so (-fPIC), any
// unimplemented opcode falls through to the original Operation::run trampoline
// so live e2e smoke works at any partial completion level.

#include "../../include/basic_game.h"
#include "../../include/game.h"
#include "../../include/game_keys.h"
#include "../../include/game_screen.h"
#include "../../include/mission.h"
#include "../../include/multiplayer_data.h"
#include "../../include/presentation_window.h"
#include "../../include/save_game.h"
#include "../../include/rgl_sound_manager.h"
#include "../../include/rgl_window_manager.h"
#include "../../include/script.h"
#include "../../include/string_manager.h"

#include "../../include/conversation_manager.h"
#include "../../include/face_generator.h"
#include "../rgl/rgl_keys.h"
#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_postfx_params.h"

extern int script_error_flag;                                                          // 0x44df094
extern int num_script_errors;                                                          // 0x44df098
extern int rgl_full_mode_activated;                                                    // 0x19dccf0
extern int rgl_full_mode_activated7;                                                   // 0x40f5b2c
extern "C" void _ZN4Game16add_xp_as_rewardEi(Game *, int);                             // 0x105d1d0
extern "C" int _ZN4Game16get_random_troopEib(Game *, int, bool);                       // 0x105a850
extern "C" int _ZN4Game29count_item_instances_on_troopEiib(Game *, int, int, bool);    // 0x1059310
extern "C" int _ZN4Game21count_troops_in_partyEiib(Game *, int, int, bool);            // 0x105d300
extern "C" int _ZN4Game27get_instance_no_by_party_idEiiii(Game *, int, int, int, int); // 0x105b6b0
extern "C" void _ZN4Game22remove_gold_from_troopEii(Game *, int, int);                 // 0xeebdf0
extern "C" void _ZN16Multiplayer_data35kick_player_later_with_notificationERKi(void *,
                                                                               const int &); // 0xe8bc30
extern "C" void _ZN7Mission18add_reinforcementsEii(Mission *, int, int);                     // 0x105c6f0
extern Conversation_manager conversation_man;                                                // 0x2106560
extern "C" void _ZN15Network_manager25get_module_client_messageER9MPL_eventRKj(Network_manager *, MPL_event &,
                                                                               const unsigned int &);
extern "C" void _ZN15Network_manager21get_module_client_intER9MPL_eventRKjRKi(Network_manager *, MPL_event &,
                                                                              const unsigned int &,
                                                                              const int &);
extern "C" void _ZN15Network_manager23get_module_client_2_intER9MPL_eventRKjRKiS5_(Network_manager *,
                                                                                   MPL_event &,
                                                                                   const unsigned int &,
                                                                                   const int &, const int &);
extern "C" void _ZN15Network_manager23get_module_client_3_intER9MPL_eventRKjRKiS5_S5_(
    Network_manager *, MPL_event &, const unsigned int &, const int &, const int &, const int &);
extern "C" void _ZN15Network_manager23get_module_client_4_intER9MPL_eventRKjRKiS5_S5_S5_(
    Network_manager *, MPL_event &, const unsigned int &, const int &, const int &, const int &, const int &);
extern "C" void _ZN14Server_network36process_server_settings_change_eventERKiS1_S1_(void *, const int &,
                                                                                    const int &, const int &);
extern "C" void _ZNSt6vectorIiSaIiEE19_M_emplace_back_auxIIiEEEvDpOT_(void *, int *);
extern "C" void _ZN14Network_player17add_event_to_sendERK9MPL_event(void *, const MPL_event &);
extern "C" void _ZN7Mission11clear_sceneEv(Mission *);                                     // 0xe9df50
extern "C" void _ZN15Network_manager21get_clear_scene_eventER9MPL_event(Network_manager *, // 0x101c420
                                                                        MPL_event &);
extern "C" void _ZN14Server_network33broadcast_event_to_players_on_mapERK9MPL_event( // 0xe9eb00
    void *, const MPL_event &);
extern "C" bool _ZNK4Game20party_can_join_partyEiib(Game *, int, int, bool);
extern "C" void _ZN14Network_player35save_picked_up_items_for_next_spawnEv(void *); // 0x1075470
// One campaign-map window change queued in Game::conv_begin/conv_end (0x818).
struct Window_change_info
{
    int type;  // 0x00
    int value; // 0x04
};

extern "C" void _ZNSt6vectorI18Window_change_infoSaIS0_EE12emplace_backIIS0_EEEvDpOT_(void *,
                                                                                      Window_change_info *);
extern "C" void _ZN17rglWindow_manager23set_tutorial_message_bgEP7rglMesh(rglWindow_manager *, rglMesh *);
extern "C" void _ZN12Meta_mission11select_sideEi(void *, int);
extern "C" rglIO_text_stream &_ZN17rglIO_text_streamlsEPKc(rglIO_text_stream *, const char *);
extern "C" void _ZN4Game12remove_partyEi(Game *, int);
extern "C" void _ZN4Game10fail_questEi(Game *, int);
extern "C" void _ZN4Game14conclude_questEi(Game *, int);
extern "C" void _ZN4Game15start_encounterEii(Game *, int, int);                                // 0xe7baf0
extern "C" void _ZN4Game22ensure_inventory_spaceEii(Game *, int, int);                         // 0x105b810
extern "C" void _ZN4Game24add_merchandise_to_troopEiiii(Game *, int, int, int, int);           // 0x10615f0
extern "C" void _ZN4Game21party_upgrade_with_xpEifi(Game *, int, float, int);                  // 0x105e410
bool check_party_no(int party_no);                                                             // 0x1029c20
extern "C" Party &_ZN14rglHash_vectorI5PartyEixEj(rglHash_vector<Party> *, unsigned int);      // 0xe77c40
extern "C" void _ZN12rglMeta_mesh12set_materialEP11rglMaterial(rglMeta_mesh *, rglMaterial *); // 0x1055eb0
extern "C" void _ZN11Custom_data11ensure_sizeERKi(Custom_data *, const int &);                 // 0x1056410
extern "C" void _ZN5Party16setup_party_iconEv(Party *);                                        // 0xe73050
extern "C" void _ZN4Game29get_accessible_point_near_posE7rglVec2fRS0_(Game *, rglVec2, float,
                                                                      rglVec2 &);                 // 0x105b130
extern "C" void _ZN14Network_player8buy_itemERKiS1_(Network_player *, const int &, const int &);  // 0x1075a00
extern "C" void _ZN4Game33inflict_casualties_to_party_groupEiiP5Party(Game *, int, int, Party *); // 0x105e8f0
extern "C" void _ZN4Game28collect_attached_parties_auxEiR5Party(Game *, int, Party &);            // 0xe790e0
bool check_register_no(int reg_no);                                                               // 0x1029b40
extern int current_operation_no;                                                                  // 0x44df09c
extern int num_game_postfx_params;                                                                // 0x31144f0
extern rglPostFX_params *game_postfx_params;                                                      // 0x31144f8
bool change_selected_postfx(const rglPostFX_params *params);                                      // 0xe2cec0
void post_message_to_screen(const rglString &text, const int &color);

// Reports a script error the way the interpreter's (stripped) 0x1029770 helper
// does: show it on screen, append it to rgl_log and count it.
static inline void report_script_error(const char *msg)
{
    char buf[0x400];
    rgl_snprintf(buf, sizeof buf, "%s; LINE NO: %d:", msg, current_operation_no);
    post_message_to_screen(rglString(buf), *(const int *)0x143c184);
    rgl_log.m_b.append(rglString(buf));
    rgl_log.m_b.append(rglString(" "));
    if (rgl_log.m_auto_flush)
    {
        if (rgl_log.discard)
            rgl_log.m_b.clear();
        else if (rgl_log.open && rgl_log.m_flushed_length < rgl_log.m_b.length)
        {
            fwrite(rgl_log.m_b.char_p() + rgl_log.m_flushed_length, 1,
                   rgl_log.m_b.length - rgl_log.m_flushed_length, rgl_log.m_file);
            rgl_log.m_flushed_length = rgl_log.m_b.length;
            fflush(rgl_log.m_file);
        }
    }
    _ZN17rglIO_text_streamlsEPKc(&rgl_log, "\n");
    num_script_errors = 1;
}

#ifdef __PIC__
extern "C" void *wbre_orig_operation_run;
#endif

// WBRE_WIP _ZN9Operation3runEPxRKiRi: fails fuzz --runs 1500 --seed 0x9e3779b97f4a7c15 (run #0): call #0 differs: target=_Z12rgl_snprintfPcmPKcz((('stack', b''), ; was EQUIV: sharded per-opcode switch verified by gate.py per implemented opcode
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
