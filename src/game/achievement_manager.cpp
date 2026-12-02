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

void Achievement_manager::check_combinational_achievements()
{
    if (!m_achievements[69].achieved && (m_achievements[20].achieved || m_achievements[21].achieved) &&
        m_achievements[66].achieved && m_achievements[17].achieved &&
        (m_achievements[14].achieved || m_achievements[68].achieved))
        unlock_achievement(69, false);
    if (!m_achievements[70].achieved && m_achievements[20].achieved && m_achievements[45].achieved &&
        (m_achievements[42].achieved || m_achievements[34].achieved) && m_achievements[63].achieved)
        unlock_achievement(70, false);
    if (!m_achievements[71].achieved && m_achievements[9].achieved && m_achievements[5].achieved &&
        m_achievements[19].achieved && m_achievements[58].achieved)
        unlock_achievement(71, false);
    if (!m_achievements[72].achieved && m_achievements[65].achieved && m_achievements[57].achieved &&
        m_achievements[19].achieved && m_achievements[56].achieved)
        unlock_achievement(72, false);
    if (!m_achievements[73].achieved && m_achievements[36].achieved &&
        (m_achievements[23].achieved || m_achievements[20].achieved) && m_achievements[65].achieved &&
        m_achievements[28].achieved)
        unlock_achievement(73, false);
    if (!m_achievements[74].achieved && m_achievements[17].achieved && m_achievements[64].achieved &&
        m_achievements[67].achieved && m_achievements[11].achieved)
        unlock_achievement(74, false);
}

void Achievement_manager::unlock_achievement(int a)
{
    unlock_achievement(a, true);
}

void Achievement_manager::unlock_achievement(int idx, bool b)
{
    if (m_flag && !rgl_config.m_0xd0)
    {
        m_achievements[idx].achieved = true;
        m_achievements[idx].achieved_dirty = true;
        m_ptr->SetAchievement(m_achievements[idx].name.char_p());
        check_combinational_achievements();
        if (b)
            store_stats();
    }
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
    m_user = SteamUser();
    m_ptr = SteamUserStats();
    if (SteamUtils())
    {
        ISteamUtils *utils = SteamUtils();
        m_server_time = utils->GetServerRealTime() & 0xffffff;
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
