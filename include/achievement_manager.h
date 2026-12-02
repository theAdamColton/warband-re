// Reconstructed Achievement_manager. The two byte-matched methods are thin
// thunks that forward to the three/two-argument overloads; those real
// implementations (and the rest of the class) reach into Steam user-stats and
// are left undefined. The thunks pass `this` through untouched, so no member
// layout is required to reproduce them.

#ifndef WBRE_ACHIEVEMENT_MANAGER_H
#define WBRE_ACHIEVEMENT_MANAGER_H

struct UserStatsStored_t; // forward decl

class Achievement_manager
{
  public:
    // defined: forward to the (int,int) / (int,int,int) overloads
    int get_achievement_stat(int a);
    void set_achievement_stat(int a, int b);

    // forward targets (real bodies touch Steam; left undefined)
    int get_achievement_stat(int a, int b);
    void set_achievement_stat(int a, int b, int c);

    // Steam-dependent, left undefined
    void unlock_achievement(int a, bool b);
    void unlock_achievement(int a);
    bool is_bool_array(int a);
    void request_stats();
    void initialize();
    int get_achievement_stat_of_bool_array(int a, int b);
    void OnUserStatsStored(UserStatsStored_t *s);
    int get_sum_of_bool_array(int a);
    ~Achievement_manager();
    void set_achievement_stat_of_bool_array(int a, int b, int c);
};

extern Achievement_manager achievement_manager;

#endif
