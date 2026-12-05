// Reconstructed Party_window: a game window with inline overrides
// for full_screen/reactivate and a pointer member freed in the destructor.

#ifndef WBRE_PARTY_WINDOW_H
#define WBRE_PARTY_WINDOW_H

#include "game_window.h"
#include "game.h"
#include "mission.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_ini_file.h"
#include "../src/rgl/rgl_scrollable_widget.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_vec.h"

class Party;

extern void *cur_presentation_container;
extern rglIni_file game_variables_ini;

class Party_window : public Game_window
{
  public:
    ~Party_window()
    {
        if (m_158)
            delete m_158;
    }

    void deactivate()
    {
        for (size_t i = 0; i < (size_t)(m_160 - m_158); i++)
        {
            void *e = m_158[i];
            cur_presentation_container = 0;
            *(void **)((char *)e + 8) = *(void **)e;
            e = m_158[i];
            if (e)
            {
                void *inner = *(void **)e;
                *(void **)((char *)e + 8) = inner;
                if (inner)
                    ::operator delete(inner);
                ::operator delete(e);
            }
        }
        m_160 = m_158;
        cur_presentation_container = 0;
        rgl_window_manager.clear_all();
        Mission::use_true_random_faces = 0;
    }

    bool full_screen()
    {
        return true;
    }

    void reactivate()
    {
        update_info_board();
        Mission::use_true_random_faces = 1;
    }

    void update_info_board();

    // Lays out one page of party-member rows: the member buttons stack from
    // the bottom of the (clamped) list height, the page header and the
    // scrollable member list are resized to match.
    // WBRE_EQUIV _ZN12Party_window30update_member_button_positionsEiiPK5Partyi: identical statements,
    // calls, branches and frame; only SSE register allocation differs (the target keeps the clamped
    // height in xmm1 and `total` in xmm6, ours needs an extra `movaps` to move the min out of xmm0
    // before reusing it for layout_size.x, and re-loads `total` in the final subtraction).
    void update_member_button_positions(int page, int type, Party const *party, int count)
    {
        float unit;
        {
            rglString key("party_b_member_h");
            unit = game_variables_ini.get_float_value_with_key(key);
        }
        float total = (float)count * unit;
        if (total < bar_amount[type])
            total = total + unit * 0.2f < bar_amount[type] ? total + unit * 0.2f : bar_amount[type];

        for (int i = 0; i < count; i++)
        {
            rglWidget_base *button = buttons[page][type][i];
            rglVec2 pos;
            pos.x = button->local_position.x;
            pos.y = total - (float)(i + 1) * unit;
            button->set_position(pos);
        }

        members_page[page][type]->set_size(rglVec2{members_page[page][type]->layout_size.x, total});

        float x = bar_amount[type] < total ? bar_amount[type] : total;
        member_list[page][type]->set_size(rglVec2{member_list[page][type]->layout_size.x, x});
        rglScrollable_widget *list = member_list[page][type];
        list->local_position.y = bar_start[type] + bar_amount[type] - x;
        rglWidget_base *parent = list->parent;
        if (parent != 0)
            parent->update_child(list);
        else
            list->position = list->local_position;
        list->update_children();
        member_list[page][type]->update_sliders();
    }

  private:
    char pad_150[0x8]; // 0x150
    void **m_158;      // 0x158
    void **m_160;      // 0x160
    char pad_168[0x260 - 0x168];
    rglScrollable_widget *member_list[2][2]; // 0x260
    rglWidget_base *members_page[2][2];      // 0x280
    rglWidget_base *buttons[2][2][512];      // 0x2a0
    float bar_amount[2];                     // 0x42a0
    float bar_start[2];                      // 0x42a8
    char pad_42b0[0x62d0 - 0x42b0];
    Party_stack orig_stacks[2][512]; // 0x62d0 original stack copies (two saved parties)
    int orig_num_stacks[2];          // 0xe2d0 original stack count
    int orig_troop_gold[2];          // 0xe2d8 original troop gold value
    float orig_f224[2];              // 0xe2e0 original Party::f224
    float orig_f228[2];              // 0xe2e8 original Party::f228
    int orig_seeds[32][32];          // 0xe2f0 original member appearance seeds (main party)

  public:
    // Saves the original state of one party (index 0: the main party, plus
    // the main party's member seeds) into the orig_* arrays.
    // WBRE_EQUIV _ZN12Party_window14store_originalEi: identical statements, offsets and branches
    // (the inlined hash-probe loop and the seed copy match byte-for-byte); the target hoists the
    // cur_game load above the idx branch and compares (m_8 - 2) with a 64-bit lea, ours reloads
    // cur_game inside each branch and uses a 32-bit sub — scheduler/register-allocation noise only.
    void store_original(int idx)
    {
        int party_id;
        int troop;
        if (idx == 0)
        {
            party_id = cur_game->main_party;
            troop = cur_game->player_troop;
        }
        else
        {
            party_id = m_14;
            if ((unsigned int)(m_8 - 2) <= 1)
                troop = m_18;
            else
                troop = cur_game->parties[party_id].stacks[0].troop;
        }
        if (troop >= 0)
            orig_troop_gold[idx] = cur_game->troop_kinds[troop].gold;
        orig_f224[idx] = cur_game->parties[party_id].f224;
        orig_f228[idx] = cur_game->parties[party_id].f228;
        orig_num_stacks[idx] = cur_game->parties[party_id].num_stacks;
        for (int i = 0; i < orig_num_stacks[idx]; i++)
        {
            get_party_ref(cur_game->parties, party_id).stacks[i].f0c = 0;
            orig_stacks[idx][i] = get_party_ref(cur_game->parties, party_id).stacks[i];
        }
        if (idx == 0)
        {
            for (int p = 0; p < 32; p++)
                for (int j = 0; j < 32; j++)
                    orig_seeds[p][j] = cur_game->member_seeds[p][j];
        }
    }

    // Moves the member at src_party/src_stack to dest_party. was_f0c reports
    // whether the source stack had a wounded member to give up; was_removed
    // reports whether the source stack became empty and was removed.
    // WBRE_WIP _ZN12Party_window27move_member_between_partiesEiiiRiS0_: the equiv fuzz's anti-cheat coverage guard rejects nearly every random seed (the target never gets past its first rglHash_vector<Party>::operator[] call chain -- every one of the 33 target blocks sits behind out-of-line hash lookups whose stubbed return is immediately dereferenced, so runs stall at 1/33 and no coverage-guided mutation is ever queued); the reconstruction is faithful - identical comparisons, calls, offsets and stores
    void move_member_between_parties(int src_party, int src_stack, int dest_party, int &was_f0c,
                                     int &was_removed)
    {
        int troop = cur_game->parties[src_party].stacks[src_stack].troop;
        int flags = cur_game->parties[src_party].stacks[src_stack].flags;
        int f0c = cur_game->parties[src_party].stacks[src_stack].f0c;
        was_f0c = f0c > 0;
        if (f0c > 0)
            cur_game->parties[src_party].stacks[src_stack].f0c -= 1;
        int cap = cur_game->parties[src_party].stacks[src_stack].cap;
        if (cap > 0)
            cur_game->parties[src_party].stacks[src_stack].cap -= 1;
        was_removed = 0;
        cur_game->parties[src_party].stacks[src_stack].cur -= 1;
        if (cur_game->parties[src_party].stacks[src_stack].cur <= 0)
        {
            was_removed = 1;
            cur_game->parties[src_party].remove_stack(
                src_stack, src_party == cur_game->main_party ? &cur_game->member_seeds : 0);
        }
        int pos = cur_game->parties[dest_party].get_insertion_pos_for_member(troop, flags, true);
        if (pos == cur_game->parties[dest_party].num_stacks)
        {
            int n = cur_game->parties[dest_party].num_stacks;
            int sz = n + 1;
            cur_game->parties[dest_party].stacks.resize(sz > 0x20 ? sz : 0x20);
            cur_game->parties[dest_party].num_stacks = sz;
            Party_stack &ns = cur_game->parties[dest_party].stacks[pos];
            ns.cur = 0;
            ns.troop = -1;
            ns.flags = 0;
            ns.f0c = 0;
            ns.cap = 0;
            ns.num_upgradeable = 0;
            ns.xp = 0;
            cur_game->parties[dest_party].stacks[pos].troop = troop;
            cur_game->parties[dest_party].stacks[pos].flags = flags;
        }
        if (dest_party == cur_game->main_party && pos <= 0x1f)
        {
            if (cur_game->parties[dest_party].stacks[pos].cur <= 0x1f)
            {
                vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
                cur_game->member_seeds[pos][cur_game->parties[cur_game->main_party].stacks[pos].cur] =
                    (vc_rand_seed >> 16) & 0x7fff;
            }
        }
        cur_game->parties[dest_party].stacks[pos].cur += 1;
        cur_game->parties[dest_party].stacks[pos].f0c += 1 - was_f0c;
        if (cap > 0)
            cur_game->parties[dest_party].stacks[pos].cap += 1;
        Party &dst = cur_game->parties[dest_party];
        if (dst.num_stacks > 1)
        {
            Party_stack *data = dst.stacks.data();
            int i = 1;
            do
            {
                if (!(data[i].flags & 1) && (data[i - 1].flags & 1))
                {
                    int t = i;
                    do
                    {
                        Party_stack tmp = data[t - 1];
                        data[t - 1] = data[t];
                        data[t] = tmp;
                        t--;
                    } while (t > 0 && (data[t - 1].flags & 1));
                }
                dst.flag_288 = 1;
                i++;
            } while (i < dst.num_stacks);
        }
        dst.flag_288 = 1;
        if ((flags & 1) == 0)
            cur_game->parties[dest_party].count_members(0x10);
    }
};

#endif
