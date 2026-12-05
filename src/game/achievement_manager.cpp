// Achievement_manager method implementations.

#include "../../include/achievement_manager.h"
#include "../../include/callback.h"
#include "../../src/rgl/rgl_gl_common.h"
#include "../../src/rgl/rgl_io.h"

#include <cstdio>
#include <utility>

static __attribute__((noinline)) bool is_bool_stat(int a)
{
    return a == 45 || a == 38;
}

static __attribute__((noinline)) bool is_bool_stat2(int a)
{
    return a == 45 || a == 38;
}

int Achievement_manager::get_achievement_stat(int a)
{
    return get_achievement_stat(a, 0);
}

// WBRE_EQUIV _ZN19Achievement_manager20get_achievement_statEii: block layout / size-load hoisting differs; same helper calls, bounds checks and bit extraction
int Achievement_manager::get_achievement_stat(int a, int b)
{
    int result = -1;
    if (!m_flag)
        return result;
    if (a == 26 || a == 7)
    {
        if (b >= m_achievements[a].stats.size() * 30)
            return result;
        goto bool_tail;
    }
    if (is_bool_stat(a))
    {
        if (b >= m_achievements[a].stats.size() * 30)
            return result;
        if (is_bool_stat2(a))
            goto bool_tail;
        goto raw_tail;
    }
    if (b >= m_achievements[a].stats.size())
        return result;

raw_tail:
    if ((unsigned)(a - 1) < 80 && b >= 0 && b < m_achievements[a].num_stats)
        result = m_achievements[a].stats[b];
    return result;

bool_tail:
    if ((unsigned)(a - 1) < 80 && b >= 0 && b < m_achievements[a].num_stats * 30)
    {
        int v = m_achievements[a].stats[b / 30] >> (b % 30);
        return (v % 2) != 0;
    }
    return result;
}

bool Achievement_manager::is_bool_array(int a)
{
    if (a == 7 || a == 26)
        return true;
    return is_bool_stat2(a);
}

void Achievement_manager::set_achievement_stat(int a, int b)
{
    set_achievement_stat(a, 0, b);
}

// WBRE_WIP _ZN19Achievement_manager20set_achievement_statEiii: bounds-check branch polarity/block layout differ; same flag, size, range, config and store path [demoted seed=0x40834def9a3ad168: run #40 (ptr): return (i32) differs: target=0x0 vs ours=0x80]
bool Achievement_manager::set_achievement_stat(int a, int b, int c)
{
    if (!m_flag)
        return true;
    if (a == 26 || a == 7 || is_bool_stat(a))
    {
        if (b >= 0 && b < m_achievements[a].stats.size() * 30)
        {
            if (rgl_config.m_0xd0)
                return false;
            if (a == 26 || a == 7 || is_bool_stat(a))
            {
                if ((unsigned)(a - 1) < 80 && b >= 0)
                {
                    if (b >= m_achievements[a].num_stats * 30)
                        return false;
                    return set_achievement_stat_of_bool_array(a, b, c);
                }
                return false;
            }
        }
        else
            return m_flag;
    }
    else
    {
        if (b < 0 || (unsigned)b >= m_achievements[a].stats.size())
            return m_flag;
        if (rgl_config.m_0xd0)
            return false;
    }
    if ((unsigned)(a - 1) < 80 && b >= 0 && b < m_achievements[a].num_stats)
    {
        m_achievements[a].stats[b] = c;
        m_achievements[a].achieved_dirty = true;
        store_stats();
        return true;
    }
    return false;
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

// WBRE_EQUIV _ZN19Achievement_manager19OnUserStatsReceivedEP19UserStatsReceived_t: 2 bytes off, stats-loop exit
// cmp operands swapped (cmp rbx,r14 vs cmp r14,rbx; SSA-version canonicalization order)
__attribute__((noinline)) void Achievement_manager::OnUserStatsReceived(UserStatsReceived_t *r)
{
    char buf[128];
    if (!m_ptr || r->m_nGameID != m_game_id)
        return;
    if (r->m_eResult == 1)
    {
        rgl_log.write("Received stats and achievements from Steam\n");
        m_flag = true;
        for (int i = 0; i < 81; i++)
            m_ptr->GetAchievement(m_achievements[i].name.char_p(), &m_achievements[i].achieved);
        for (int i = 0; i < 81; i++)
        {
            for (int j = 0; j < m_achievements[i].num_stats; j++)
            {
                int value;
                sprintf(buf, "%s_%d", m_achievements[i].name.char_p(), j);
                if (m_ptr->GetStat(buf, &value))
                    m_achievements[i].stats.push_back(value);
                else
                    m_achievements[i].stats.push_back(-1);
            }
        }
    }
    else
    {
        snprintf(buf, sizeof buf, "RequestStats - failed, %d\n", r->m_eResult);
        rgl_log.write(buf);
    }
}

// WBRE_EQUIV _ZN19Achievement_manager17OnUserStatsStoredEP17UserStatsStored_t: same guards, same stack UserStatsReceived_t (garbage m_steamIDUser ignored by callee) and same call; only the dead-field init sequence (garbage-preserving masks vs omitted stores) and block layout differ
void Achievement_manager::OnUserStatsStored(UserStatsStored_t *s)
{
    if (s->m_nGameID != m_game_id)
        return;
    if (s->m_eResult != 8)
        return;
    UserStatsReceived_t r;
    r.m_nGameID = s->m_nGameID;
    r.m_eResult = 1;
    OnUserStatsReceived(&r);
}

// WBRE_EQUIV _ZN19Achievement_manager34get_achievement_stat_of_bool_arrayEii: same magic-div quotient/remainder, shift fixup (cmov) and signed-parity test; only register allocation/scheduling of the division sequence differs
bool Achievement_manager::get_achievement_stat_of_bool_array(int a, int b)
{
    int shift = b % 30;
    if (shift < 0)
        shift += 30;
    int v = m_achievements[a].stats[b / 30] >> shift;
    int r = v % 2;
    return r != 0;
}

// WBRE_EQUIV _ZN19Achievement_manager21get_sum_of_bool_arrayEi: identical loop body and exit path; only address-reg choice (rax vs rsi) and loop-back cmp operand order differ
__attribute__((noinline)) int Achievement_manager::get_sum_of_bool_array(int a)
{
    int sum = 0;
    int count = m_achievements[a].num_stats * 30;
    if (count <= 0)
        return sum;
    int i = 0;
    do
    {
        int r = (m_achievements[a].stats[i / 30] >> (i % 30)) % 2;
        sum += (r != 0);
        i++;
    } while (i != count);
    return sum;
}

// WBRE_EQUIV _ZN19Achievement_manager11store_statsEv: identical dirty-check, stats loop, SUM path and flag clear; hot path byte-identical to +0xb5, but GCC 5.4 lays the SUM block out inline with inverted branch polarity where the target keeps it cold after the epilogue (block placement/polarity only)
void Achievement_manager::store_stats()
{
    char buf[128];
    for (int i = 0; i < 81; i++)
    {
        Achievement_entry &e = m_achievements[i];
        if (e.achieved_dirty)
        {
            for (int j = 0; j < e.num_stats; j++)
            {
                sprintf(buf, "%s_%d", e.name.char_p(), j);
                m_ptr->SetStat(buf, e.stats[j]);
            }
            if (i == 7 || i == 26 || is_bool_stat(i))
            {
                sprintf(buf, "%s_SUM", e.name.char_p());
                m_ptr->SetStat(buf, get_sum_of_bool_array(i));
            }
            e.achieved_dirty = false;
        }
    }
    m_ptr->StoreStats();
}

void Achievement_manager::OnAchievementStored(UserAchievementStored_t *s)
{
    char buf[128];
    if (s->m_nGameID != m_game_id)
        return;
    if (s->m_nMaxProgress == 0)
    {
        snprintf(buf, sizeof buf, "Achievement '%s' unlocked!", s->m_rgchAchievementName);
        rgl_log.write(buf);
    }
    else
    {
        snprintf(buf, sizeof buf, "Achievement '%s' progress callback, (%d,%d)\n", s->m_rgchAchievementName,
                 s->m_nCurProgress, s->m_nMaxProgress);
        rgl_log.write(buf);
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
        m_game_id = utils->GetAppID() & 0xffffff;
    }
    m_flag = false;
    request_stats();
}

// WBRE_EQUIV _ZN19Achievement_manager34set_achievement_stat_of_bool_arrayEiii: identical mask/rol/store sequences and returns; GCC 5.4 inverts branch polarity (set-path fall-through vs target's clear-path) and block layout
bool Achievement_manager::set_achievement_stat_of_bool_array(int a, int b, int c)
{
    int index = b / 30;
    int shift = b % 30;
    if (shift < 0)
        shift += 30;
    uint32_t v = (uint32_t)m_achievements[a].stats[index];
    if (c == 0)
    {
        v &= 0x3fffffffu;
        v &= (0xfffffffeu << shift) | (0xfffffffeu >> (32 - shift));
        m_achievements[a].stats[index] = (int)v;
        m_achievements[a].achieved_dirty = true;
        store_stats();
        return true;
    }
    else
    {
        v |= 1u << shift;
        if ((int)v < 0)
            return false;
        m_achievements[a].stats[index] = (int)v;
        m_achievements[a].achieved_dirty = true;
        store_stats();
        return true;
    }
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
