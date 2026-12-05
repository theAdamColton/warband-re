// Free functions: mission ticking.

#include "../../include/basic_game.h"
#include "../../include/mission.h"

static __attribute__((noinline)) void tick_mission_impl(const float &dt)
{
    if (cur_mission)
        cur_mission->tick(dt, true);
}

void tick_mission(const float &dt)
{
    if (__builtin_expect(basic_game.mode == 0, 0))
        return;
    tick_mission_impl(dt);
}
