#ifndef WBRE_TACTICAL_WINDOW_H
#define WBRE_TACTICAL_WINDOW_H

#include "basic_game.h"
#include "game.h"
#include "game_window.h"
#include "language_manager.h"
#include "mission.h"
#include "multiplayer_data.h"
#include "rgl_window_manager.h"
#include "widget_create.h"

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

    // Id of the camera-attachable agent closest to the camera target, or -1
    // when there is none. In multiplayer (network_manager.field_0 >= 2) only
    // agents of the local player's team count.
    // WBRE_WIP _ZN15Tactical_window36find_closest_camera_attachable_agentEv: fails gate --seed 0x3c6ef372fe94f82a (run #33): stop mismatch: target=pages vs ours=fault:0x8; was EQUIV: same skip-first-valid scan,
    // per-iteration num reload, team gate and distance update; the target keeps the agent pointer in r12
    // across the camera_attachable call and peels the first valid check, while our GCC keeps only the id and
    // recomputes the chunk address after the call (codegen only).
    int find_closest_camera_attachable_agent()
    {
        int result = -1;
        int num = cur_mission->agents.num;
        if (num > 0)
        {
            int id = 0;
            while (!cur_mission->agents[id].valid)
            {
                id++;
                if (num == id)
                    return -1;
            }
            result = -1;
            float best = 10000000000.0f;
            for (;;)
            {
                if (id >= num)
                    break;
                Agent &agent = cur_mission->agents[id];
                if (agent.camera_attachable())
                {
                    if (network_manager.field_0 <= 1u ||
                        agent.team == multiplayer_data.players[multiplayer_data.local_player_slot].team)
                    {
                        float dy = m_46c.y - agent.position.y;
                        float dx = m_46c.x - agent.position.x;
                        float dz = m_46c.z - agent.position.z;
                        float dist = dz * dz + (dy * dy + dx * dx);
                        if (dist < best)
                        {
                            best = dist;
                            result = id;
                        }
                    }
                }
                num = cur_mission->agents.num;
                id++;
                if (num <= id)
                    break;
                while (id != num && !cur_mission->agents[id].valid)
                    id++;
            }
        }
        return result;
    }

    // Id of the next camera-attachable agent when cycling the camera target in
    // direction `dir` (> 0 forward, <= 0 backward) from the current camera agent
    // m_4bc; when the scan runs off one end it wraps and scans from the other
    // end. -1 when no agent qualifies. In multiplayer (network_manager.field_0
    // >= 2) only agents of the local player's team count.
    // WBRE_EQUIV _ZN15Tactical_window33find_next_camera_attachable_agentERKi: same two-pass scan (start
    // after m_4bc via next()/backward valid skip, per-iteration first()/num reloads, camera_attachable +
    // MP team gate, forward/backward valid skips, wrap from the other end); the target keeps the id in
    // r12/spill slots and peels loop iterations with duplicated skip blocks, while our GCC shares one loop
    // body (codegen only).
    int find_next_camera_attachable_agent(int const &dir)
    {
        if (cur_mission->agents.num == 0)
            return -1;
        int id = m_4bc;
        if (dir > 0)
        {
            cur_mission->agents.next(id);
        }
        else
        {
            id = m_4bc - 1;
            int first = cur_mission->agents.first();
            if (id >= first && !cur_mission->agents[id].valid)
            {
                do
                {
                    id--;
                } while (id >= first && !cur_mission->agents[id].valid);
            }
        }
        for (;;)
        {
            int first = cur_mission->agents.first();
            if (dir > 0)
            {
                if (cur_mission->agents.num <= id)
                    break;
            }
            else if (id < first)
                break;
            Agent &agent = cur_mission->agents[id];
            if (agent.camera_attachable())
            {
                if (network_manager.field_0 <= 1u ||
                    agent.team == multiplayer_data.players[multiplayer_data.local_player_slot].team)
                    return id;
            }
            if (dir > 0)
            {
                id++;
                if (id < cur_mission->agents.num && !cur_mission->agents[id].valid)
                {
                    int x = id + 1;
                    while (cur_mission->agents.num != x && !cur_mission->agents[x].valid)
                        x++;
                    id = x;
                }
            }
            else
            {
                id--;
                int first2 = cur_mission->agents.first();
                if (id >= first2 && !cur_mission->agents[id].valid)
                {
                    do
                    {
                        id--;
                    } while (id >= first2 && !cur_mission->agents[id].valid);
                }
            }
        }
        // The scan ran off the end: wrap and scan from the other end.
        if (dir <= 0)
            id = cur_mission->agents.num - 1;
        else
            id = cur_mission->agents.first();
        for (;;)
        {
            int first = cur_mission->agents.first();
            if (dir > 0)
            {
                if (cur_mission->agents.num <= id)
                    break;
            }
            else if (id < first)
                break;
            Agent &agent = cur_mission->agents[id];
            if (agent.camera_attachable())
            {
                if (network_manager.field_0 <= 1u ||
                    agent.team == multiplayer_data.players[multiplayer_data.local_player_slot].team)
                    return id;
            }
            if (dir > 0)
            {
                id++;
                if (id < cur_mission->agents.num && !cur_mission->agents[id].valid)
                {
                    int x = id + 1;
                    while (cur_mission->agents.num != x && !cur_mission->agents[x].valid)
                        x++;
                    id = x;
                }
            }
            else
            {
                id--;
                int first2 = cur_mission->agents.first();
                if (id >= first2 && !cur_mission->agents[id].valid)
                {
                    do
                    {
                        id--;
                    } while (id >= first2 && !cur_mission->agents[id].valid);
                }
            }
        }
        return -1;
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

    // WBRE_EQUIV _ZN15Tactical_window17open_chat_textboxEv: same creation/configuration, mode-dependent
    // language text selection, unhide/focus/clear/set_text sequence, calls and stores; the target keeps
    // the early set_text slot in r12 (extra callee-saved push, 0x168 frame, temporaries at -0xc0)
    // while our GCC uses r14 and places them at -0xb0, plus a one-instruction reload difference.
    virtual void open_chat_textbox()
    {
        if (!m_text_box)
        {
            int unknown = 0;
            float f4 = 0.02f;
            float f3 = 0.6f;
            float f2 = 0.5f;
            float f1 = 0.2f;
            m_text_box = widget_create_text_box_simple(m_container, "", "", f1, f2, f3, f4, unknown);

            m_chat_widget = new rglWidget_base();
            m_chat_widget->set_position(rglVec2{0.2f, 0.53f});
            {
                rglVec2 text_size = {0.02f, 0.02f};
                typedef void (*set_text_size_fn)(rglWidget_base *, const rglVec2 &);
                ((set_text_size_fn *)(*(void ***)m_chat_widget))[0x100 / sizeof(void *)](m_chat_widget,
                                                                                         text_size);
                unsigned int value = 0x200;
                typedef void (*set_text_flags_fn)(rglWidget_base *, const unsigned int &);
                ((set_text_flags_fn *)(*(void ***)m_chat_widget))[0x110 / sizeof(void *)](m_chat_widget,
                                                                                          value);
                unsigned int color = 0xffffffff;
                typedef void (*set_text_color_fn)(rglWidget_base *, const unsigned int &);
                ((set_text_color_fn *)(*(void ***)m_chat_widget))[0x180 / sizeof(void *)](m_chat_widget,
                                                                                          color);
            }
            typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
            ((add_child_fn *)(*(void ***)m_container))[0x1e8 / sizeof(void *)](m_container, m_chat_widget);
        }

        if (cur_game->m_19630 == 1)
            m_chat_widget->set_text(language_manager.get_text(rglString("ui_send_message_all")));
        else if (cur_game->m_19630 == 2)
            m_chat_widget->set_text(language_manager.get_text(rglString("ui_send_message_team")));
        else
            m_chat_widget->set_text(language_manager.get_text(rglString("ui_command_line")));

        m_text_box->unhide();
        m_chat_widget->unhide();
        typedef void (*focus_obtained_fn)(rglWidget_base *);
        ((focus_obtained_fn *)(*(void ***)m_text_box))[0x170 / sizeof(void *)](m_text_box);
        *reinterpret_cast<char *>(reinterpret_cast<char *>(m_text_box) + 0x329) = 0;
        m_text_box->set_text(m_540);
    }

    // WBRE_EQUIV _ZN15Tactical_window5resetEv: fails fuzz --runs 1500 --seed 0x3c6ef372fe94f82a (run #444): written pages differ: target_only=['0x100000000', '0x100019000']; was EQUIV: identical stores/values; only GCC constant-load, spill and store scheduling (xmm register roles, basic_game float load placement) differs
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
    rglContainer_widget *m_container; // 0x150
    Pointer_array widgets;            // 0x158
    char pad_168[0x178 - 0x168];      // 0x168
    rglText_box_simple *m_text_box;   // 0x178
    rglWidget_base *m_chat_widget;    // 0x180
    char pad_188[0x3fc - 0x188];      // 0x188
    int m_3fc;                        // 0x3fc
    int m_400;                        // 0x400
    float m_404;                      // 0x404
    char pad_408[0x42c - 0x408];      // 0x408
    int m_42c;                        // 0x42c
    int m_430;                        // 0x430
    float m_434;                      // 0x434 camera height offset (10.0)
    char pad_438[0x46c - 0x438];      // 0x438
    rglVec3 m_46c;                    // 0x46c camera target (x/y from mission bounds, z = ground + 10)
    int m_47c;                        // 0x47c
    float m_480;                      // 0x480
    int m_484;                        // 0x484
    int m_488;                        // 0x488
    int m_48c;                        // 0x48c
    float m_490;                      // 0x490
    char m_494;                       // 0x494
    char pad_495[0x4a0 - 0x495];      // 0x495
    float m_4a0;                      // 0x4a0
    float m_4a4;                      // 0x4a4
    float m_4a8;                      // 0x4a8
    float m_4ac;                      // 0x4ac
    char pad_4b0[0x4b4 - 0x4b0];      // 0x4b0
    int m_4b4;                        // 0x4b4
    int m_4b8;                        // 0x4b8
    int m_4bc;                        // 0x4bc
    int m_4c0;                        // 0x4c0
    char pad_4c4[0x4f8 - 0x4c4];      // 0x4c4
    float m_4f8;                      // 0x4f8
    char m_4fc;                       // 0x4fc
    char m_4fd;                       // 0x4fd
    char pad_4fe[0x504 - 0x4fe];      // 0x4fe
    char m_504;                       // 0x504
    char m_505;                       // 0x505
    char pad_506[0x508 - 0x506];      // 0x506
    int m_508;                        // 0x508
    int m_50c;                        // 0x50c
    int m_510;                        // 0x510
    char pad_514[0x528 - 0x514];      // 0x514
    int m_528;                        // 0x528
    int m_52c;                        // 0x52c
    int m_530;                        // 0x530
    int m_534;                        // 0x534
    char m_538;                       // 0x538
    char pad_539[0x540 - 0x539];      // 0x539
    rglString m_540;                  // 0x540
    char pad_5d8[0x5e8 - 0x5d8];      // 0x5d8
    char m_5e8;                       // 0x5e8
    char pad_5e9[0x5f0 - 0x5e9];      // 0x5e9
    void *m_5f0;                      // 0x5f0
    int m_5f8;                        // 0x5f8
    int m_5fc;                        // 0x5fc
    char m_600;                       // 0x600
    char pad_601[0x618 - 0x601];      // 0x601
    int m_618;                        // 0x618
};

#endif
