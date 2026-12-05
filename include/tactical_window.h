#ifndef WBRE_TACTICAL_WINDOW_H
#define WBRE_TACTICAL_WINDOW_H

#include "basic_game.h"
#include "game.h"
#include "game_window.h"
#include "mission.h"
#include "rgl_window_manager.h"

extern void *cur_presentation_container;

class Pointer_array
{
  public:
    ~Pointer_array()
    {
        if (start)
            operator delete(start);
    }

    void *start; // 0x00
    void *end;   // 0x08
};

class Tactical_window : public Game_window
{
  public:
    ~Tactical_window() {}
    void deactivate()
    {
        for (size_t i = 0; i < (size_t)((long)((char *)widgets.end - (char *)widgets.start) >> 3); i++)
        {
            void *entry = ((void **)widgets.start)[i];
            cur_presentation_container = 0;
            *(void **)((char *)entry + 8) = *(void **)entry;
            entry = ((void **)widgets.start)[i];
            if (entry)
            {
                void *inner = *(void **)entry;
                *(void **)((char *)entry + 8) = inner;
                if (inner)
                    ::operator delete(inner);
                ::operator delete(entry);
            }
        }
        widgets.end = widgets.start;
        cur_presentation_container = 0;
        rgl_window_manager.clear_all();
    }

    bool full_screen()
    {
        return true;
    }

    // WBRE_EQUIV _ZN15Tactical_window13mouse_visibleEv: same guards, count and element flag tests;
    // the target derives the count with a signed `sar` and walks the array with an index in rax, while
    // our GCC uses an unsigned `shr` and a pointer-increment induction variable (codegen only).
    virtual bool mouse_visible()
    {
        if (cur_game->m_19634 != 0)
            return true;
        size_t count = (size_t)((char *)widgets.end - (char *)widgets.start) / 8;
        for (size_t i = 0; i < count; i++)
        {
            void *widget = ((void **)widgets.start)[i];
            if ((*(unsigned char *)((char *)widget + 0x1c) & 1) == 0)
                return true;
        }
        return false;
    }

    // WBRE_EQUIV _ZN15Tactical_window5resetEv: identical stores/values; only GCC constant-load, spill and store scheduling (xmm register roles, basic_game float load placement) differs
    virtual void reset()
    {
        basic_game.field_7f61 = 0;
        cur_game->field_754 = 0;
        m_404 = 10.0f;
        m_4fd = 0;
        m_4a0 = 75.0f;
        m_3fc = 0;
        m_400 = 0;
        m_46c.y = (cur_mission->field_d784 + cur_mission->field_d78c) * 0.5f;
        m_46c.x = (cur_mission->field_d780 + cur_mission->field_d788) * 0.5f;
        m_46c.z = 0;
        float height;
        rglQuad *quad;
        cur_mission->scene->get_ground_height_at(m_46c, height, quad);
        m_42c = 0;
        m_434 = 10.0f;
        m_430 = 0;
        m_47c = 0;
        m_480 = -0.2f;
        m_48c = 0;
        m_490 = -0.2f;
        m_494 = 0;
        m_46c.z = height + 10.0f;
        m_4b8 = -1;
        m_4bc = -1;
        m_4c0 = -1;
        m_5f8 = -2;
        m_4f8 = basic_game.field_7f68;
        m_5fc = -1;
        m_600 = 0;
        m_4b4 = -1;
        cur_game->m_197f0 = 0;
        m_504 = 0;
        m_484 = 0;
        m_488 = 0;
        m_4a4 = -1000000.0f;
        m_4a8 = -1000000.0f;
        m_4ac = -1000000.0f;
        m_4fc = 0;
        m_505 = 0;
        m_508 = 0;
        m_50c = 0;
        m_510 = 0;
        m_528 = 0;
        m_52c = 0;
        m_530 = 0;
        m_534 = -1;
        m_538 = 0;
        m_5e8 = 0;
        m_5f0 = 0;
        m_618 = -1;
    }

  protected:
    char pad_150[0x158 - 0x150]; // 0x150
    Pointer_array widgets;       // 0x158
    char pad_168[0x3fc - 0x168]; // 0x168
    int m_3fc;                   // 0x3fc
    int m_400;                   // 0x400
    float m_404;                 // 0x404
    char pad_408[0x42c - 0x408]; // 0x408
    int m_42c;                   // 0x42c
    int m_430;                   // 0x430
    float m_434;                 // 0x434 camera height offset (10.0)
    char pad_438[0x46c - 0x438]; // 0x438
    rglVec3 m_46c;               // 0x46c camera target (x/y from mission bounds, z = ground + 10)
    int m_47c;                   // 0x47c
    float m_480;                 // 0x480
    int m_484;                   // 0x484
    int m_488;                   // 0x488
    int m_48c;                   // 0x48c
    float m_490;                 // 0x490
    char m_494;                  // 0x494
    char pad_495[0x4a0 - 0x495]; // 0x495
    float m_4a0;                 // 0x4a0
    float m_4a4;                 // 0x4a4
    float m_4a8;                 // 0x4a8
    float m_4ac;                 // 0x4ac
    char pad_4b0[0x4b4 - 0x4b0]; // 0x4b0
    int m_4b4;                   // 0x4b4
    int m_4b8;                   // 0x4b8
    int m_4bc;                   // 0x4bc
    int m_4c0;                   // 0x4c0
    char pad_4c4[0x4f8 - 0x4c4]; // 0x4c4
    float m_4f8;                 // 0x4f8
    char m_4fc;                  // 0x4fc
    char m_4fd;                  // 0x4fd
    char pad_4fe[0x504 - 0x4fe]; // 0x4fe
    char m_504;                  // 0x504
    char m_505;                  // 0x505
    char pad_506[0x508 - 0x506]; // 0x506
    int m_508;                   // 0x508
    int m_50c;                   // 0x50c
    int m_510;                   // 0x510
    char pad_514[0x528 - 0x514]; // 0x514
    int m_528;                   // 0x528
    int m_52c;                   // 0x52c
    int m_530;                   // 0x530
    int m_534;                   // 0x534
    char m_538;                  // 0x538
    char pad_539[0x540 - 0x539]; // 0x539
    rglString m_540;             // 0x540
    char pad_5d8[0x5e8 - 0x5d8]; // 0x5d8
    char m_5e8;                  // 0x5e8
    char pad_5e9[0x5f0 - 0x5e9]; // 0x5e9
    void *m_5f0;                 // 0x5f0
    int m_5f8;                   // 0x5f8
    int m_5fc;                   // 0x5fc
    char m_600;                  // 0x600
    char pad_601[0x618 - 0x601]; // 0x601
    int m_618;                   // 0x618
};

#endif
