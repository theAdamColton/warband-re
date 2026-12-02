// Mission_object methods (scene-prop instances; see include/mission.h).
#include "../../include/mission.h"

extern unsigned long rgl_cur_msec[5]; // per timer type

// Schedule the object for removal secs seconds from now.
void Mission_object::prune_after_secs(const float &secs)
{
    prune = true;
    prune_msec = rgl_cur_msec[prune_timer_type] - (int)(-secs * 100000.0f);
}
