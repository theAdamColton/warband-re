// Achievement_manager thunks. Each is a forward to the matching wider
// overload: the two-arg `set_achievement_stat` passes its second argument into
// the third slot with zero in the middle; the one-arg `get_achievement_stat`
// appends a zero. The wide overloads themselves are undefined (Steam).

#include "../../include/achievement_manager.h"
#include "../../include/callback.h"

int Achievement_manager::get_achievement_stat(int a)
{
    return get_achievement_stat(a, 0);
}

void Achievement_manager::set_achievement_stat(int a, int b)
{
    set_achievement_stat(a, 0, b);
}

template size_t CCallback<Achievement_manager, UserAchievementStored_t, false>::GetCallbackSizeBytes();
template size_t CCallback<Achievement_manager, UserStatsReceived_t, false>::GetCallbackSizeBytes();
template size_t CCallback<Achievement_manager, UserStatsStored_t, false>::GetCallbackSizeBytes();

template void CCallback<Achievement_manager, UserAchievementStored_t, false>::Run(void *);
template void CCallback<Achievement_manager, UserAchievementStored_t, false>::Run(void *, bool,
                                                                                  unsigned long long);
template void CCallback<Achievement_manager, UserStatsReceived_t, false>::Run(void *);
template void CCallback<Achievement_manager, UserStatsReceived_t, false>::Run(void *, bool,
                                                                              unsigned long long);
template void CCallback<Achievement_manager, UserStatsStored_t, false>::Run(void *);
template void CCallback<Achievement_manager, UserStatsStored_t, false>::Run(void *, bool, unsigned long long);
