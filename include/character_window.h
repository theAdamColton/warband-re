// Reconstructed Character_window: a Game_window that overrides deactivate
// (clears the window manager and destroys its scene) and full_screen (true).

#ifndef WBRE_CHARACTER_WINDOW_H
#define WBRE_CHARACTER_WINDOW_H

#include "game_window.h"
#include "game.h"
#include "module_ini_options.h"
#include "rgl_window_manager.h"
#include "tableau_manager_data.h"
#include "../src/rgl/rgl_button.h"
#include "../src/rgl/rgl_scene.h"
#include "../src/rgl/rgl_widget.h"

#include <string.h>

extern Module_ini_options module_ini_options;
extern int option_dislay_wp[7];

static __attribute__((noinline)) void weapon_class_caption(int type, char *out)
{
    if (type == 0)
    {
        rglString key("ui_one_handed_weapons");
        strcpy(out, language_manager.get_text(key).char_p());
    }
    else if (type == 1)
    {
        rglString key("ui_two_handed_weapons");
        strcpy(out, language_manager.get_text(key).char_p());
    }
    else if (type == 2)
    {
        rglString key("ui_polearms");
        strcpy(out, language_manager.get_text(key).char_p());
    }
    else if (type == 3)
    {
        rglString key("ui_archery");
        strcpy(out, language_manager.get_text(key).char_p());
    }
    else if (type == 4)
    {
        rglString key("ui_crossbows");
        strcpy(out, language_manager.get_text(key).char_p());
    }
    else if (type == 5)
    {
        rglString key("ui_throwing");
        strcpy(out, language_manager.get_text(key).char_p());
    }
    else if (type == 6)
    {
        rglString key("ui_firearms");
        strcpy(out, language_manager.get_text(key).char_p());
    }
}

class Character_window : public Game_window
{
  public:
    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
        if (scene)
        {
            delete scene;
            scene = 0;
        }
    }

    // WBRE_EQUIV _ZN16Character_window28adjust_character_image_ratioEP14rglWidget_baseRKib: identical guards, ratio expression, calls and values; only the block layout (compute block inline vs out of line, inverted m_4ea0 branch polarity), xmm registers and stack slots differ
    void adjust_character_image_ratio(rglWidget_base *widget, int const &index, bool param_3)
    {
        if (!widget || index < 0)
            return;
        Tableau_manager_data *data = &tableau_manager.data[index];
        float a_x = data->mesh_a.x;
        if (a_x != 0.0f)
            return;
        float b_x = data->mesh_b.x;
        float a_y = data->mesh_a.y;
        float w = b_x - a_x;
        float h = data->mesh_b.y - a_y;
        float scale = 1.0f;
        if (rgl_window_manager.m_4ea0 == 0 ||
            (rgl_window_manager.m_4ea1 == 0 && !(rgl_window_manager.m_feb8 <= 0.5f)))
        {
            float ratio = ((float)rgl_window_manager.m_c38 * w) /
                          ((float)rgl_window_manager.m_client_height * h * (w / h));
            if (!(ratio > 1.0f))
                return;
            scale = ratio * 0.75f;
        }
        float scaled_w = w / scale;
        rglVec2 mesh_a_rect{0.0f, a_y};
        rglVec2 mesh_b_rect{scaled_w, h};
        widget->meshes[0]->rescale_mesh_2d(mesh_a_rect, mesh_b_rect);
        if (param_3)
        {
            rglTrueVec3 offset{b_x * 0.5f - scaled_w * 0.5f, 0.0f, 0.0f};
            widget->meshes[0]->translate_vertices(offset);
        }
    }

    void restore_stats()
    {
        Troop_kind *t = &cur_game->troop_kinds[m_18];
        t->f2dc = f_8f4;
        t->f2e0 = f_8f8;
        int v = f_8fc;
        t->health = f_8f0;
        t->f2e4 = v;
        t->strength = f_8c4;
        t->agility = f_8c8;
        t->f298 = f_8cc;
        t->f29c = f_8d0;
        for (int i = 0; i < 6; i++)
            t->skill_levels[i] = f_900[i];
        for (int i = 0; i < 7; i++)
            t->f2b8[i] = f_8d4[i];
    }

    ~Character_window() {}

    // WBRE_EQUIV _ZN16Character_window19update_skill_levelsEv: same calls, offsets, branches and values; GCC spills the pre-script rank where the target keeps it in r15, giving a 0x10 larger frame and different instruction scheduling
    void update_skill_levels()
    {
        if (!f_890 || f_5f0 <= 0)
            return;
        for (int i = 0; i < f_5f0; i++)
        {
            int rank = cur_game->troop_kinds[m_18].get_skill_level(f_548[i]);
            int cap = skills[f_548[i]].max_level;
            if (rank < cap)
                cap = rank;

            basic_game.scratch = 0;
            cur_game->run_game_script(0x1b, m_18, f_548[i]);

            rank += (int)basic_game.scratch;
            if (rank < 0)
                rank = 0;
            else
            {
                int max = skills[f_548[i]].max_level;
                if (rank > max)
                    rank = max;
            }

            unsigned int color;
            char num[512];
            rgl_snprintf(num, sizeof num, "%d", rank);

            if (cap < rank)
                color = 0xff009900;
            else if (cap > rank)
                color = 0xff990000;
            else
                color = 0xff000000;
            f_2a8[i]->set_text_color(color);
            f_2a8[i]->set_text(rglString(num));

            f_3f8[i]->hide();
            if (cur_game->troop_kinds[m_18].f2dc > 0)
            {
                Troop_kind *troop = &cur_game->troop_kinds[m_18];
                int cur = troop->get_skill_level(f_548[i]);
                if (cur < skills[f_548[i]].max_level)
                {
                    int attr = skills[f_548[i]].flags & 0xf;
                    int value = (&troop->strength)[attr];
                    int divisor = module_ini_options.m_268;
                    if (divisor <= 0)
                        divisor = 1;
                    if (cur < value / divisor)
                        f_3f8[i]->unhide();
                }
            }
        }
    }

    // WBRE_WIP _ZN16Character_window10update_wpsEv: logic follows the disassembly (caption, threshold, option and falloff checks); EQUIV fuzz only reaches 1/56 target blocks, so equivalence cannot be verified
    void update_wps()
    {
        static const int tier_dist[11] = {60, 100, 140, 180, 220, 260, 300, 340, 380, 420, 460};
        Troop_kind *troop = &cur_game->troop_kinds[m_18];
        for (int i = 0; i < 7; i++)
        {
            char caption[512];
            char line[512];
            weapon_class_caption(i, caption);
            rgl_snprintf(line, sizeof line, "%s:  %d", caption, (int)cur_game->troop_kinds[m_18].f2b8[i]);
            f_7f0[i]->set_text(rglString(line));

            if (troop->f2e4 > 0)
            {
                float stat = troop->f2b8[i];
                int level = cur_game->troop_kinds[m_18].get_skill_level(0x1b);
                basic_game.scratch = 0;
                cur_game->run_game_script(0x1b, m_18, 0x1b);
                level += (int)basic_game.scratch;
                if (level < 0)
                    level = 0;
                else
                {
                    int max = skills[0x1b].max_level;
                    if (level > max)
                        level = max;
                }

                if ((float)tier_dist[level] >= stat && option_dislay_wp[i] != 0)
                {
                    int tier = troop->get_skill_level(0x1b);
                    int top = 10;
                    int max = skills[0x1b].max_level;
                    if (max <= 10)
                        top = max;
                    if (tier > top)
                        tier = top;
                    float threshold = (float)tier_dist[tier];

                    int rounded = (int)stat;
                    float value = stat;
                    int steps = 0;
                    do
                    {
                        float falloff = 70.0f / (value + 70.0f);
                        if (value > threshold)
                            falloff = falloff / (value - threshold + 20.0f) * 20.0f;
                        if (value > 50.0f)
                            falloff *= 0.65f;
                        if (value > 100.0f)
                            falloff *= 0.65f;
                        if (value > 150.0f)
                            falloff *= 0.65f;
                        if (value > 200.0f)
                            falloff *= 0.65f;
                        if (value > 250.0f)
                            falloff *= 0.65f;
                        if (value > 300.0f)
                            falloff *= 0.65f;
                        if (value > 350.0f)
                            falloff *= 0.65f;
                        if (value > 400.0f)
                            falloff *= 0.65f;
                        if (value > 450.0f)
                            falloff *= 0.65f;
                        if (value > 500.0f)
                            falloff *= 0.65f;
                        if (value > 550.0f)
                            falloff *= 0.65f;
                        if (value > 600.0f)
                            falloff *= 0.65f;
                        if (value > 650.0f)
                            falloff *= 0.65f;
                        if (value > 700.0f)
                            falloff *= 0.65f;
                        value = falloff + falloff + value;
                        steps++;
                        int cur = (int)value;
                        if (cur > rounded)
                            break;
                    } while (steps < 1000);

                    if (troop->f2e4 >= steps)
                    {
                        f_828[i]->unhide();
                        continue;
                    }
                }
            }
            f_828[i]->hide();
        }
    }

  private:
    char pad_150[0x2a8 - 0x150]; // 0x150
    rglWidget_base *f_2a8[0x2a]; // 0x2a8 skill level labels
    rglButton_base *f_3f8[0x2a]; // 0x3f8 skill upgrade buttons
    int f_548[0x2a];             // 0x548 skill ids of the visible rows
    int f_5f0;                   // 0x5f0 number of skill rows
    char pad_5f4[0x608 - 0x5f4]; // 0x5f4
    rglScene *scene;             // 0x608
    char pad_610[0x7f0 - 0x610]; // 0x610
    rglWidget_base *f_7f0[7];    // 0x7f0 weapon proficiency labels
    rglButton_base *f_828[7];    // 0x828 weapon proficiency increment buttons
    char pad_860[0x890 - 0x860]; // 0x860
    bool f_890;                  // 0x890 skills page visible
    char pad_891[0x8c4 - 0x891]; // 0x891
    int f_8c4;
    int f_8c8;
    int f_8cc;
    int f_8d0;
    float f_8d4[7];
    float f_8f0;
    int f_8f4;
    int f_8f8;
    int f_8fc;
    int f_900[6];
};

#endif
