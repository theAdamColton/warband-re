// Simple_trigger_list: the simple triggers of a scene-prop kind; they run
// either on a script event (interval < -1) or once an interval elapsed.

#include "../../include/mob_kind.h"
#include "../../include/game.h"
#include "../../include/script.h"

#include "../rgl/rgl_timer.h"

#include <math.h>

// WBRE_WIP _ZN19Simple_trigger_list4tickEi: same control flow and semantics; only codegen differs (ours [demoted seed=0x38185bb39a6574a5: run #171 (m4:0x40118040=1): stop mismatch: target=calls vs ours=pages]
// hoists the loop-invariant event & 1 into r15 and lays the two shared run_aux call sites out differently).
void Simple_trigger_list::tick(int event)
{
    for (int i = 0; i < num_triggers; i++)
    {
        Simple_trigger &trigger = triggers[i];
        float interval = trigger.interval;
        if (interval < -1.0f)
        {
            float floor_value = floorf(interval);
            int event_no = (int)floor_value;
            if (interval - floor_value > 0.5f)
                event_no++;
            if (event == event_no)
            {
                int num_params = 0;
                long long params[16];
                trigger.block.run_aux(event, 0, num_params, params, -1);
            }
        }
        else
        {
            unsigned long now = rgl_cur_msec[trigger.timer.type];
            if ((float)(long long)(now - trigger.timer.start_msec) / 100000.0f < interval)
                ; // not time yet
            else if (event >= 0)
            {
                trigger.timer.start_msec = now;
                int num_params = 0;
                long long params[16];
                trigger.block.run_aux(event, 0, num_params, params, -1);
            }
        }
        // A pending window change of type 0x12 stops the whole list.
        long long pending = cur_game->conv_end - cur_game->conv_begin;
        if (event > 0 && (event & 1) && (pending >> 3) != 0 && *(int *)(cur_game->conv_end - 8) == 0x12)
            return;
    }
}
