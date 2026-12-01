#include "../rgl/rgl_vec.h"

// Minimal rglQuad: only the 32-bit field at offset 0x08 is accessed by
// Party::set_move_mode_point (compared as an int); the rest of the layout is
// unneeded for the code reconstructed here.
struct rglQuad
{
    char pad_0[8]; // 0x00
    int id;        // 0x08
};

// Party is a large game object; only the members touched by
// set_move_mode_point are modelled, at their absolute offsets from the object
// start. The leading pad stands in for the rest of the class (including any
// vtable) so the offsets match the original.
class Party
{
  public:
    void set_move_mode_point(const rglVec2 &p, rglQuad *q);

  private:
    char pad_0[0x5370];             // 0x0000
    int move_point_reset;           // 0x5370
    int move_point_kind;            // 0x5374
    int move_point_valid;           // 0x5378
    char pad_537c[0x5388 - 0x537c]; // 0x537c
    int move_mode;                  // 0x5388
    rglVec2 move_point;             // 0x538c
    char pad_5394[0x5398 - 0x5394]; // 0x5394
    rglQuad *move_quad;             // 0x5398
};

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
