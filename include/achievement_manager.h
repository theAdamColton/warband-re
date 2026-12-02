// Reconstructed Achievement_manager. The class contains an embedded array of
// achievement entries (192 bytes each) accessed via pointer arithmetic, plus a
// Steam user-stats interface pointer and a flag byte.

#ifndef WBRE_ACHIEVEMENT_MANAGER_H
#define WBRE_ACHIEVEMENT_MANAGER_H

#include <cstdint>

#include "../src/rgl/rgl_string.h"

// Minimal Steam interface: ISteamUserStats. Vtable offsets must match:
//   vfunc 0 (0x00): RequestCurrentStats
//   vfunc 3 (0x18): SetStat(char*, int)
//   vfunc 7 (0x38): SetAchievement(char*)
//   vfunc 10 (0x50): StoreStats
class ISteamUserStats
{
  public:
    virtual bool RequestCurrentStats() = 0;
    virtual bool f1() = 0;
    virtual bool f2() = 0;
    virtual void SetStat(char *name, int value) = 0;
    virtual void f4() = 0;
    virtual bool f5() = 0;
    virtual bool f6() = 0;
    virtual void SetAchievement(char *name) = 0;
    virtual void f8() = 0;
    virtual void f9() = 0;
    virtual bool StoreStats() = 0;
};

// Minimal Steam interface: ISteamUser. Vfunc 1 (offset 0x08) is BIsLoggedIn.
class ISteamUser
{
  public:
    virtual void f0() = 0;
    virtual bool BIsLoggedIn() = 0;
};

// Minimal Steam interface: ISteamUtils. Vfunc 9 (offset 0x48) returns uint32.
class ISteamUtils
{
  public:
    virtual void *f0() = 0;
    virtual bool f1() = 0;
    virtual int f2() = 0;
    virtual uint32_t f3() = 0;
    virtual uint32_t f4() = 0;
    virtual float f5() = 0;
    virtual float f6() = 0;
    virtual bool f7() = 0;
    virtual void f8(bool) = 0;
    virtual uint32_t GetServerRealTime() = 0;
};

ISteamUserStats *SteamUserStats();
ISteamUser *SteamUser();
ISteamUtils *SteamUtils();

struct UserStatsStored_t;   // forward decl
struct UserStatsReceived_t; // forward decl

// One achievement entry, 192 bytes.
struct Achievement_entry
{
    rglString name;                         // 0x00
    char unknown[0x98 - sizeof(rglString)]; // 0x08
    bool achieved;                          // 0x98
    bool achieved_dirty;                    // 0x99
    char unknown2[0xc0 - 0x9a];
};

class Achievement_manager
{
  public:
    int get_achievement_stat(int a);
    void set_achievement_stat(int a, int b);
    int get_achievement_stat(int a, int b);
    void set_achievement_stat(int a, int b, int c);

    void unlock_achievement(int a, bool b);
    void unlock_achievement(int a);
    bool is_bool_array(int a);
    bool request_stats();
    void initialize();
    int get_achievement_stat_of_bool_array(int a, int b);
    void OnUserStatsStored(UserStatsStored_t *s);
    void OnUserStatsReceived(UserStatsReceived_t *r);
    int get_sum_of_bool_array(int a);
    ~Achievement_manager();
    void set_achievement_stat_of_bool_array(int a, int b, int c);
    void check_combinational_achievements();
    void store_stats();

  private:
    char m_head[0x80];
    Achievement_entry m_achievements[80]; // 0x80
    char m_tail[0xb8];                    // 0x3c80
    uint64_t m_server_time;               // 0x3d38
    ISteamUser *m_user;                   // 0x3d40
    ISteamUserStats *m_ptr;               // 0x3d48
    bool m_flag;                          // 0x3d50
};

extern Achievement_manager achievement_manager;

#endif
