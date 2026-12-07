// Reconstructed Map_window: a game window that occupies the full screen.
// Inherits from Game_window (vtable + int members + two rglStrings, 0x150
// bytes); adds an rglString at 0x1d8, an rglString at 0x270, an int at 0x308,
// and load_state fields at 0x43c+.

#ifndef WBRE_MAP_WINDOW_H
#define WBRE_MAP_WINDOW_H

#include "game.h"
#include "game_window.h"
#include "language_manager.h"
#include "module_ini_options.h"
#include "game_party_template.h"
#include "party.h"
#include "rgl_math.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_renderer.h"
#include "../src/rgl/rgl_scene_widget.h"
#include "../src/rgl/rgl_text_box.h"
#include "widget_create.h"

#include <cstddef>

extern Module_ini_options module_ini_options;

// The map window's scene widget: the pointer kept at Map_window+0x158 and
// created in activate(). set_context_menu reads its camera frame, the
// world-to-screen mapping and the depth-projection flag; the offsets are
// pinned from the disassembly.
struct map_scene_widget
{
    char pad_000[0x1a4];
    float screen_x; // 0x1a4 x base of the screen mapping
    float screen_y; // 0x1a8 y base of the screen mapping
    char pad_1ac[8];
    float scale_x; // 0x1b4 x scale of the screen mapping
    float scale_y; // 0x1b8 y scale of the screen mapping
    char pad_1bc[0x21c];
    unsigned char project; // 0x3d8 divide the view axes by the depth
    char pad_3d9[0xc7];
    rglMatrix_frame frame; // 0x4a0 view frame (its rows are the axes)
    float range_x0;        // 0x4e0
    float range_x1;        // 0x4e4
    float range_y0;        // 0x4e8
    float range_y1;        // 0x4ec
    float depth_scale;     // 0x4f0
};

static_assert(offsetof(map_scene_widget, frame) == 0x4a0, "map_scene_widget layout");

// The label the context menu shows for a party: the party's own str_10 when its
// f_a8 flag is set, otherwise the language-manager text of str_b0 (falling back
// to str_10 when there is no entry).
static inline const rglString *map_context_menu_party_name(Party &party)
{
    if (party.f_a8)
        return &party.str_10;
    const rglString *text = language_manager.get_data_text(party.str_b0);
    return text ? text : &party.str_10;
}

// The binary's context-menu state lives in the .bss run just before
// average_sb_check_interval (0x19dcd48): old_cm_mouseover_index at 0x19dcd34
// and old_cm_game_object_id at 0x19dcd38. Reaching them through the anchor
// keeps the references on the binary's own objects.
extern int average_sb_check_interval[]; // 0x19dcd48
#define CM_MOUSEOVER_INDEX average_sb_check_interval[-5]
#define CM_GAME_OBJECT_ID average_sb_check_interval[-4]

// Party reference by id without the end_id check (callers that already bound
// id by end_id); mirrors the target's inlined hash lookup, which resolves a
// failed probe to the sentinel slot chunks[-1][15].
static inline Party &map_party_ref(rglHash_vector<Party> &parties, unsigned int id)
{
    int index = game_party_slot_index(parties, id);
    Party *const *chunks = parties.items.chunks.data();
    return chunks[index >> 4][index & 15];
}

class Map_window : public Game_window
{
  public:
    virtual ~Map_window() {}
    // Stores the campaign-map info-text scale from f_464, then walks the live
    // party slots; for each party with a map entity and the 0x400 flag but
    // without the 0x80000 flag it sets flag_289, resuming the slot scan one
    // past the looked-up party's own slot.
    // WBRE_EQUIV _ZN10Map_window18update_label_scaleEv: identical slot scans,
    // the same five inlined hash probes (including the failed-probe sentinel
    // chunks[-1][15]) and both end_id checks with rgl_error; GCC 5.4 keeps one
    // fewer callee-saved register, rotates the scan loops and lays out the
    // shared probe blocks differently, so only codegen differs.
    void update_label_scale()
    {
        Game *game = cur_game;
        float scale = f_464 * 0.07f;
        scale = scale + 1.0f;
        scale = scale * 0.8f;
        game->field_14444 = scale;
        rglHash_vector<Party> &parties = game->parties;
        int num_allocated = parties.items.num_allocated;
        int end = parties.end_id;
        int id = end;
        if (num_allocated >= 1)
        {
            for (int i = 0;;)
            {
                Party &party = parties.items[i];
                if (party.valid == 1)
                {
                    id = party.id;
                    break;
                }
                i++;
                if (i == num_allocated)
                    break;
            }
        }
        for (;;)
        {
            if ((unsigned)end <= (unsigned)id)
                return;
            Party &party = map_party_ref(parties, (unsigned)id);
            if (party.map_entity)
            {
                Party &party2 = map_party_ref(parties, (unsigned)id);
                if (party2.flags & 0x400)
                {
                    Party &party3 = get_party_ref(parties, (unsigned)id);
                    if (!(party3.flags & 0x80000))
                        get_party_ref(parties, (unsigned)id).flag_289 = 1;
                }
            }
            int slot = game_party_slot_index(parties, (unsigned)id) + 1;
            id = end;
            if (num_allocated > slot)
            {
                for (int i = slot;;)
                {
                    Party &next = parties.items[i];
                    if (next.valid == 1)
                    {
                        id = next.id;
                        break;
                    }
                    i++;
                    if (num_allocated == i)
                        break;
                }
            }
        }
    }
    virtual bool full_screen()
    {
        return true;
    }
    // The campaign-map tooltip of track `no`: the player's tracking skill (0x10)
    // picks a rounding step, then a title line (battleground / track), the
    // "hours" line and the "size" line are drawn (the size line gains a "+" when
    // the count is the 0xff sentinel). Skills above 3 also name the faction
    // template that owns the track, but only once every seven template ids.
    // WBRE_EQUIV _ZN10Map_window14describe_trackEi: identical skill/track reads, the same
    // round-step clamps, key lookups, draw calls and template colour selection;
    // GCC 5.4 keeps cur_game in r13 across the calls (the target reloads it twice),
    // hoists the flags test and lays the shared key/draw blocks out differently,
    // so only codegen differs.
    void describe_track(int no)
    {
        Game *game = cur_game;
        int skill = game->parties[game->main_party].get_skill_level(0x10);
        Track &info = game->tracks[no];
        if (info.flags & 0x10000000)
            rgl_window_manager.add_overlay_mesh_line(language_manager.get_text(rglString("ui_battleground")),
                                                     0.02f, 0xfff0e0d0u, true);
        else
            rgl_window_manager.add_overlay_mesh_line(language_manager.get_text(rglString("ui_tracks")), 0.02f,
                                                     0xfff0e0d0u, true);
        if (skill > 1)
        {
            char buf[512];
            int hours = (int)info.f14;
            int step = (2 - skill) * 2;
            int round = hours / 3 + step;
            if (round < 1)
                round = 1;
            else if (round > 10)
                round = 10;
            int lo = (hours / round) * round;
            int hi = lo + round - 1;
            if (lo < 1)
                lo = 1;
            else if (lo > 0x20)
                lo = 0x20;
            if (hi < 1)
                hi = 1;
            else if (hi > 0x20)
                hi = 0x20;
            if (lo != hi)
                rgl_snprintf(buf, sizeof buf,
                             language_manager.get_text(rglString("ui_between_hours")).char_p(), lo, hi);
            else if (lo > 1)
                rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_n_hours")).char_p(),
                             lo);
            else
                rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_1_hour")).char_p());
            {
                rglString text(buf);
                rgl_window_manager.add_overlay_mesh_line(text, 0.025f, 0xfff0f0f0u, true);
            }

            int size = info.flags & 0xff;
            int round2 = size / 3 + step;
            if (round2 < 1)
                round2 = 1;
            else if (round2 > 10)
                round2 = 10;
            int lo2 = (size / round2) * round2;
            int hi2 = lo2 + round2 - 1;
            if (lo2 < 1)
                lo2 = 1;
            if (hi2 < 1)
                hi2 = 1;
            if (info.flags & 0x10000000)
                rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_combatants")).char_p(),
                             size);
            else if (lo2 != hi2)
                rgl_snprintf(buf, sizeof buf,
                             language_manager.get_text(rglString("ui_party_size_between")).char_p(), lo2,
                             hi2);
            else
                rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_party_size")).char_p(),
                             size);
            {
                rglString text(buf);
                if (size == 0xff)
                    text.append('+');
                rgl_window_manager.add_overlay_mesh_line(text, 0.025f, 0xfff0f0f0u, true);
            }
        }
        if (skill > 3 && !(info.flags & 0x10000000))
        {
            int n = (info.flags >> 8) & 0xff;
            if (n != 0 && n != 0xff)
            {
                if (skill <= 9 && n % 7 >= skill - 3)
                    return;
                Party_template_data &tmpl = party_templates[n];
                char *row = game->field_141f8 + (long)tmpl.f13c * 0xd48;
                const rglString *name;
                unsigned int color;
                if (module_ini_options.m_174)
                {
                    name = language_manager.get_data_text(tmpl.data_name);
                    if (!name)
                        name = &tmpl.data_name;
                    color = *(unsigned int *)(row + 0x13c);
                }
                else
                {
                    color = game->get_color_from_stance(*(float *)(row + 0x140), 1);
                    name = language_manager.get_data_text(tmpl.data_name);
                    if (!name)
                        name = &tmpl.data_name;
                }
                rgl_window_manager.add_overlay_mesh_line(*name, 0.025f, color, true);
            }
        }
    }
    // WBRE_EQUIV _ZN10Map_window13mouse_visibleEv: same tests; GCC inverts the
    // m_4ea1 branch and keeps the float compare cold, giving 56 vs 67 bytes
    virtual bool mouse_visible()
    {
        if (!rgl_renderer.m_d6ac)
            return true;
        return rgl_window_manager.m_4ea0 && (rgl_window_manager.m_4ea1 || rgl_window_manager.m_feb8 <= 0.5f);
    }
    virtual void deactivate()
    {
        rgl_window_manager.clear_all();
        field_308 = -1;
        string_270 = "";
    }
    virtual void save_state(rglIO_Stream &stream) const
    {
        stream << vec_43c;
        stream << vec_44c;
        stream << f_45c;
        stream << f_460;
        stream << f_464;
    }
    virtual void load_state(rglIO_Stream &stream)
    {
        stream >> vec_43c;
        stream >> vec_44c;
        stream >> f_45c;
        stream >> f_460;
        stream >> f_464;
    }

    // Rebuilds the campaign-map context menu for party `no`: updates the
    // binary's remembered menu state, deletes the pending context-mesh, then
    // (when the menu state allows) draws the party's name line coloured by its
    // stance towards the player party plus one line per menu entry, and
    // reprojects the party position into rgl_window_manager.m_4e88/m_4e8c when
    // the selected object changed. The two default-constructed rglStrings are
    // the target's own unused locals; they are kept so the ctor/dtor calls
    // stay.
    // WBRE_EQUIV _ZN10Map_window16set_context_menuEi: identical state updates,
    // menu draws, projection math (the same rot_s/rot_f/rot_u viewport form as
    // rglScene_widget::get_screen_pos_from_world_pos) and bbox clamps; GCC 5.4
    // spills `no`/old_cm_game_object_id to stack slots, keeps fewer callee-
    // saved registers and lays the shared store blocks out differently, so only
    // codegen differs.
    void set_context_menu(int no)
    {
        rglString unused_str_1;
        rglString unused_str_2;
        int old_cm_game_object_id = CM_GAME_OBJECT_ID; // read before the update below
        Game *game = cur_game;
        if (cm_state != 0)
        {
            CM_MOUSEOVER_INDEX = game->cm_mouseover;
            CM_GAME_OBJECT_ID = no;
            cm_fade = 0.0f;
        }
        else
        {
            if (old_cm_game_object_id == no && game->cm_mouseover == CM_MOUSEOVER_INDEX && cm_fade < 1.0f)
                return;
            CM_MOUSEOVER_INDEX = game->cm_mouseover;
            CM_GAME_OBJECT_ID = no;
            cm_fade = 0.0f;
        }
        if (rgl_window_manager.m_c78)
            delete rgl_window_manager.m_c78;
        rgl_window_manager.m_c78 = 0;
        rgl_window_manager.m_4e94 = 0.0f;
        if (cm_state < 0)
            return;
        Party &party = game->parties[no];
        float px = party.map_pos_x;
        float py = party.map_pos_y;
        float pz = party.map_pos_z;
        int state = cm_state;
        if (state == 0)
        {
            unsigned int color;
            if (!module_ini_options.m_174)
            {
                int main_party_id = game->main_party;
                if (no == main_party_id)
                    color = game->get_color_from_stance(1.0f, 1);
                else
                {
                    int faction = game->parties[no].f214;
                    int main_faction = game->parties[main_party_id].f214;
                    float relation = *(float *)(game->field_141f8 + (long)faction * 0xd48 +
                                                (long)main_faction * 4 + 0x140);
                    color = game->get_color_from_stance(relation, 1);
                }
            }
            else
            {
                int faction = game->parties[no].f214;
                color = *(unsigned int *)(game->field_141f8 + (long)faction * 0xd48 + 0x13c);
            }
            const rglString *text;
            if (module_ini_options.m_1ec)
                text = &party.str_b0;
            else if (party.f_a8)
                text = &party.str_10;
            else
            {
                const rglString *found = language_manager.get_data_text(party.str_b0);
                text = found ? found : &party.str_10;
            }
            rgl_window_manager.add_context_menu_mesh_line(*text, 0.021f, color);
            for (int i = 0; i < game->cm_menu_count; i++)
            {
                unsigned int entry_color = (i == game->cm_mouseover) ? 0xffff0000u : 0xffffffffu;
                rgl_window_manager.add_context_menu_mesh_line(game->cm_strings[i], 0.015f, entry_color);
            }
        }
        else if (state == 1)
        {
            for (int i = 0; i < game->cm_menu_count; i++)
            {
                unsigned int entry_color = (i == game->cm_mouseover) ? 0xffff0000u : 0xffffffffu;
                rgl_window_manager.add_context_menu_mesh_line(game->cm_strings[i], 0.015f, entry_color);
            }
        }
        if (no != old_cm_game_object_id)
        {
            rglScene_widget *widget = m_scene_widget;
            const rglRender_context &c = widget->m_context;
            float dx = px - c.m_camera_pos.x;
            float dy = py - c.m_camera_pos.y;
            float dz = pz - c.m_camera_pos.z;
            float a = c.m_proj.rot_s.y * dy + c.m_proj.rot_s.x * dx;
            a += c.m_proj.rot_s.z * dz;
            float b = c.m_proj.rot_f.y * dy + c.m_proj.rot_f.x * dx;
            b += c.m_proj.rot_f.z * dz;
            if (c.m_perspective)
            {
                float u = c.m_proj.rot_u.y * dy + c.m_proj.rot_u.x * dx;
                u += c.m_proj.rot_u.z * dz;
                if (u > 0.0f)
                {
                    a = -1.0f;
                    b = -1.0f;
                }
                else
                {
                    float scale = -c.m_1d0;
                    a = (a * scale) / u;
                    b = (b * scale) / u;
                }
            }
            rgl_window_manager.m_4e88 =
                (a - c.m_viewport[0]) * widget->layout_size.x / (c.m_viewport[1] - c.m_viewport[0]) +
                widget->position.x;
            rgl_window_manager.m_4e8c =
                (b - c.m_viewport[3]) * widget->layout_size.y / (c.m_viewport[2] - c.m_viewport[3]) +
                widget->position.y;
            if (rgl_window_manager.m_4e88 > 0.95f)
                rgl_window_manager.m_4e88 = 0.95f;
            else if (rgl_window_manager.m_4e88 < 0.05f)
                rgl_window_manager.m_4e88 = 0.05f;
            if (rgl_window_manager.m_c78)
            {
                rglVec3 min;
                rglVec3 max;
                rgl_window_manager.m_c78->compute_bounding_box(min, max, false);
                if (rgl_window_manager.m_4e88 + min.x < 0.011f)
                    rgl_window_manager.m_4e88 = 0.011f - min.x;
                else if (rgl_window_manager.m_4e88 + max.x > 0.989f)
                    rgl_window_manager.m_4e88 = 0.989f - max.x;
                if (rgl_window_manager.m_4e8c + min.y < 0.061f)
                    rgl_window_manager.m_4e8c = 0.061f - min.y;
                else if (rgl_window_manager.m_4e8c + max.y > 0.739f)
                    rgl_window_manager.m_4e8c = 0.739f - max.y;
            }
        }
    }

    // WBRE_EQUIV _ZN10Map_window17open_chat_textboxEv: same creation/configuration/focus sequence,
    // calls and stores; the target keeps the early set_text slot in r12 (so it pushes an extra
    // callee-saved register and uses a 0x168 frame), while our GCC reuses r14 for both the early
    // slot and the text box and places the temporaries 0x10 higher (register/stack allocation only).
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
                unsigned int value = 0x200;
                rglVec2 text_size = {0.02f, 0.02f};
                typedef void (*set_text_size_fn)(rglWidget_base *, const rglVec2 &);
                ((set_text_size_fn *)(*(void ***)m_chat_widget))[0x100 / sizeof(void *)](m_chat_widget,
                                                                                         text_size);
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

        m_chat_widget->set_text(language_manager.get_text(rglString("ui_command_line")));
        m_text_box->unhide();
        m_chat_widget->unhide();
        m_text_box->focus_obtained();
        *reinterpret_cast<char *>(reinterpret_cast<char *>(m_text_box) + 0x329) = 0;
        m_text_box->set_text(string_1d8);
    }

  private:
    rglContainer_widget *m_container; // 0x150
    rglScene_widget *m_scene_widget;  // 0x158 the campaign-map scene widget
    char pad_160[0x1c8 - 0x160];      // 0x160
    rglText_box_simple *m_text_box;   // 0x1c8
    rglWidget_base *m_chat_widget;    // 0x1d0
    rglString string_1d8;             // 0x1d8
    rglString string_270;             // 0x270
    int field_308;                    // 0x308
    char pad_30c[0x43c - 0x30c];      // 0x30c
    rglVec3 vec_43c;                  // 0x43c
    rglVec3 vec_44c;                  // 0x44c
    float f_45c;                      // 0x45c
    float f_460;                      // 0x460
    float f_464;                      // 0x464
    char pad_468[0x47c - 0x468];
    float cm_fade; // 0x47c context-menu fade timer
    char pad_480[0x484 - 0x480];
    int cm_state;                // 0x484 context-menu state (0: none, 1: redraw entries, 2: mesh only)
    char pad_488[0x490 - 0x488]; // 0x488 (the window is 0x490 bytes)
};

#endif
