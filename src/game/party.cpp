// Reconstructed Party methods (campaign-map party). See include/party.h for the
// class layout. Only the methods that converge against the target are defined
// here; the rest are declared in the header and left out of line.
//
// Build flags are those used for the binary: -O2 -fstack-protector-strong
// -D_FORTIFY_SOURCE=2, non-PIC.

#include "../../include/game.h" // Party, rglQuad, Party_stack, Troop_kind, Map_event, cur_game
#include "../../include/basic_game.h"

// External state and helpers that live in other translation units.
struct Module_ini_options
{
    char pad_0[0xa8]; // 0x00
    float f_a8;       // 0xa8
    int f_b4;         // 0xb4
    int f_b8;         // 0xb8
    int f_bc;         // 0xbc
};
extern Module_ini_options module_ini_options;

extern int skills[]; // skills[235] @ 0x3ac, skills[355] @ 0x58c

// Small game-state helpers reached by tail call; the originals live elsewhere.
float get_visibility_helper();

void Party::set_move_mode_point(const rglVec2 &p, rglQuad *q)
{
    move_mode = 1;
    move_quad = q;
    move_point = p;
    if (move_point_kind != q->id)
    {
        move_point_reset = 0;
        move_point_valid = 1;
    }
}

void Party::set_move_mode_hold()
{
    move_mode = 0;
    move_point_reset = 0;
    move_point_valid = 0;
}

float Party::get_visibility() const
{
    if (visibility == -1)
        return get_visibility_helper();
    return 1.0f;
}

void Party::update_speed_multiplier()
{
    basic_game.scratch = 100;
    cur_game->run_game_script(0x1e, id, 0);
    speed = (float)basic_game.scratch / 100.0f;
}
