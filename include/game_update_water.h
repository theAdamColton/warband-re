// Campaign-map water animation: Game::update_water advances the wave phase of
// four entity lists stored in basic_game (0x7cf8/0x7d28/0x7d40/0x7d10). The
// entries are opaque pointers to objects with float fields at fixed offsets;
// the wave speeds come from module_ini_options, which game.h itself must not
// declare (several translation units give it a different local layout).

#ifndef WBRE_GAME_UPDATE_WATER_H
#define WBRE_GAME_UPDATE_WATER_H

#include "game.h"

extern unsigned long rgl_cur_msec[];
extern float rgl_dt[];

namespace wbre
{
struct Water_options
{
    char pad_0[0xe0];
    float speed_x1; // 0xe0 wave speed (list 0x7d28), doubled for list 0x7d40
    float speed_y1; // 0xe4
    char pad_e8[0xec - 0xe8];
    float speed_x2; // 0xec wave speed (list 0x7d10)
    float speed_y2; // 0xf0
};
} // namespace wbre

extern wbre::Water_options module_ini_options;

// The wave fields are written through float stores that the entity pointers
// (and the vector heads they were loaded from) may alias; a may_alias type
// keeps the element loads and the per-iteration size check from being
// commoned away, as in the target build.
typedef float water_float __attribute__((may_alias));

// WBRE_EQUIV _ZN4Game12update_waterEv: fails fuzz --runs 1500 --seed 0x9e3779b97f4a7c15 (run #88): stop mismatch: target=pages vs ours=steps; was EQUIV: identical phase division, per-list field
// updates and reload/size-check loop shape (kept via may_alias stores); GCC
// 5.4 schedules the independent loads, multiplies and branch polarity
// (ja vs jb) differently.
inline void Game::update_water()
{
    float phase = (float)((long)rgl_cur_msec[0] % 1000000000) / 100000.0f;

    std::vector<char *> &list_a = basic_game.vec_7cf8;
    for (size_t i = 0; i < list_a.size(); i++)
    {
        char *e = list_a[i];
        *(water_float *)(e + 0x360) = *(water_float *)(e + 0x360) + (-0.02f * rgl_dt[0]);
        e = list_a[i];
        *(water_float *)(e + 0x370) = *(water_float *)(e + 0x360);
        e = list_a[i];
        *(water_float *)(e + 0x16c) = phase;
    }

    std::vector<char *> &list_b = basic_game.vec_7d28;
    float dx_b = module_ini_options.speed_x1 * 3.0f * rgl_dt[0];
    float dy_b = module_ini_options.speed_y1 * 3.0f * rgl_dt[0];
    for (size_t i = 0; i < list_b.size(); i++)
    {
        char *e = list_b[i];
        *(water_float *)(e + 0x35c) = *(water_float *)(e + 0x35c) + dx_b;
        e = list_b[i];
        *(water_float *)(e + 0x360) = *(water_float *)(e + 0x360) + dy_b;
        e = list_b[i];
        *(water_float *)(e + 0x36c) = *(water_float *)(e + 0x35c);
        e = list_b[i];
        *(water_float *)(e + 0x370) = *(water_float *)(e + 0x360);
        e = list_b[i];
        *(water_float *)(e + 0x16c) = phase;
    }

    std::vector<char *> &list_c = basic_game.vec_7d40;
    float dx_c = (module_ini_options.speed_x1 + module_ini_options.speed_x1) * rgl_dt[0];
    float dy_c = (module_ini_options.speed_y1 + module_ini_options.speed_y1) * rgl_dt[0];
    for (size_t i = 0; i < list_c.size(); i++)
    {
        char *e = list_c[i];
        *(water_float *)(e + 0x35c) = *(water_float *)(e + 0x35c) - dx_c;
        e = list_c[i];
        *(water_float *)(e + 0x360) = *(water_float *)(e + 0x360) - dy_c;
        e = list_c[i];
        *(water_float *)(e + 0x36c) = *(water_float *)(e + 0x35c);
        e = list_c[i];
        *(water_float *)(e + 0x370) = *(water_float *)(e + 0x360);
        e = list_c[i];
        *(water_float *)(e + 0x16c) = phase;
    }

    std::vector<char *> &list_d = basic_game.vec_7d10;
    float dx_d = module_ini_options.speed_x2 * rgl_dt[0];
    float dy_d = module_ini_options.speed_y2 * rgl_dt[0];
    for (size_t i = 0; i < list_d.size(); i++)
    {
        char *e = list_d[i];
        *(water_float *)(e + 0x35c) = *(water_float *)(e + 0x35c) + dx_d;
        e = list_d[i];
        *(water_float *)(e + 0x360) = *(water_float *)(e + 0x360) + dy_d;
        e = list_d[i];
        *(water_float *)(e + 0x36c) = *(water_float *)(e + 0x35c);
        e = list_d[i];
        *(water_float *)(e + 0x370) = *(water_float *)(e + 0x360);
        e = list_d[i];
        *(water_float *)(e + 0x16c) = phase;
    }
}

#endif // WBRE_GAME_UPDATE_WATER_H