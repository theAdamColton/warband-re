// Achievement_manager method implementations.

#include "../../include/achievement_manager.h"
#include "../../include/callback.h"
#include "../../src/rgl/rgl_gl_common.h"

int Achievement_manager::get_achievement_stat(int a)
{
    return get_achievement_stat(a, 0);
}

void Achievement_manager::set_achievement_stat(int a, int b)
{
    set_achievement_stat(a, 0, b);
}

void Achievement_manager::unlock_impl(int idx, bool b)
{
    char *p = m_data + idx * 192;
    p[0x118] = 1;
    p[0x119] = 1;
    m_ptr->SetAchievement(reinterpret_cast<rglString *>(p + 0x80)->char_p());
    check_combinational_achievements();
    if (b)
        store_stats();
}

void Achievement_manager::unlock_achievement(int a, bool b)
{
    if (!m_flag || rgl_config.m_0xd0)
        return;
    unlock_impl(a, b);
}

void Achievement_manager::unlock_achievement(int a)
{
    if (!m_flag || rgl_config.m_0xd0)
        return;
    unlock_impl(a, true);
}

bool Achievement_manager::request_stats()
{
    if (!SteamUserStats())
        return false;
    if (!SteamUser())
        return false;
    if (!SteamUser()->BIsLoggedIn())
        return false;
    return SteamUserStats()->RequestCurrentStats();
}

void Achievement_manager::initialize()
{
    *(ISteamUser **)(m_data + 0x3d40) = SteamUser();
    m_ptr = SteamUserStats();
    if (SteamUtils())
    {
        ISteamUtils *utils = SteamUtils();
        *(uint64_t *)(m_data + 0x3d38) = utils->GetServerRealTime() & 0xffffff;
    }
    m_flag = false;
    request_stats();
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
