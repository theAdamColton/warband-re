// Free functions: command-line style command states and missile range queries.

#include "../../include/item.h"
#include "../rgl/rgl_string.h"
#include "../../include/agent.h"

// Command states parsed from menu command strings: 0 none, 1 sort, 2 ?, 3 ?, 4 ?
int get_command_state_with_command(const rglString &command)
{
    if (command == "-s" || command == "-S")
        return 1;
    if (command == "-n" || command == "-N")
        return 2;
    if (command == "-p" || command == "-P")
        return 3;
    if (command == "-m" || command == "-M")
        return 4;
    return 0;
}

// Maximum missile range for a shot with `item` fired by `agent`.
// WBRE_EQUIV _Z21get_missile_max_rangeRK4ItemPK5Agent: identical otherwise; GCC lays out the last type-range test inverted (jbe to an out-of-line 0.55 block) instead of the target's ja-over with the mul as fall-through
float get_missile_max_range(const Item &item, const Agent *agent)
{
    float range = agent->get_shoot_speed() * 2.0f;
    if (agent->horse_agent_no >= 0)
        range *= 0.9f;
    if (item.item_id >= 0)
    {
        int type = item_kinds[item.item_id].properties & 0xff;
        if (type == 10)
            range *= 0.65f;
        else if (type == 8)
            range *= 0.9f;
        else if ((unsigned)(type - 16) < 2)
            range *= 0.55f;
    }
    int accuracy = item.accuracy();
    int product = accuracy * item.accuracy();
    float factor = (float)product * 0.0001f;
    return range * (factor < 1.0f ? factor : 1.0f);
}