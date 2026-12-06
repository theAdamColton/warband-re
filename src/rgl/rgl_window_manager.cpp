// rglWindow_manager out-of-line methods.

// The target keeps its rgl_rm.get_ui_font_material() calls out of line in this
// TU, so the inline body must not be inlined here (guard read before
// rgl_resource_manager.h parses the class).
#define WBRE_NO_INLINE_GET_UI_FONT_MATERIAL

#include "../../include/rgl_window_manager.h"
#include "../../include/basic_game.h"
#include "rgl_gl_common.h"
#include "rgl_mesh_lod.h"
#include "rgl_popup.h"
#include "rgl_font.h"
#include "rgl_resource_manager.h"

// Unnamed .data int 0x10 bytes past the section base: set by
// set_overlay_mesh_position, read back when flag == 2.
extern char data_start[];
#define overlay_position_mode (*(int *)(data_start + 0x10))

struct rglSound_properties;
class rglSound
{
  public:
    void play_sound(rglSound_properties *props) const;
};
class rglSound_manager
{
  public:
    rglSound *get_sound(int const &id);
};
extern rglSound_manager rgl_sound_manager;

extern "C"
{
    int SDL_ShowCursor(int toggle);
    int SDL_SetRelativeMouseMode(int enabled);
}

// Per-window reset block inside rglWindow_manager: 32 of them, stride 0x3d0,
// starting at offset 0x8508. init() resets the five two-pointer lists and
// zeroes the leading qword.
namespace rglWindow_reset_block_layout
{
struct block
{
    long long zero_qword; // 0x00
    char pad_08[0x68 - 0x08];
    char *list_e_begin; // 0x68
    char *list_e_end;   // 0x70
    char pad_78[0x80 - 0x78];
    char *list_b_begin; // 0x80
    char *list_b_end;   // 0x88
    char pad_90[0x98 - 0x90];
    char *list_c_begin; // 0x98
    char *list_c_end;   // 0xa0
    char pad_a8[0xb0 - 0xa8];
    char *list_d_begin; // 0xb0
    char *list_d_end;   // 0xb8
    char pad_c0[0xc8 - 0xc0];
    char *list_a_begin; // 0xc8
    char *list_a_end;   // 0xd0
};
} // namespace rglWindow_reset_block_layout

// WBRE_EQUIV _ZN17rglWindow_manager4initEv: same 32-iteration reset (two float arrays,
// clear_mesh_links_nomaterial, the four size-checked list resets with the same shift/magic
// tests, the 0x20-stride owned-pointer delete loop and the leading qword zero); GCC hoists
// the three division magics into registers and allocates the loop cursors differently
// (366 vs 377 bytes)
void rglWindow_manager::init()
{
    m_4eb0 = 0;
    m_4eb4 = 0;
    for (int i = 0; i < 32; i++)
    {
        m_fdb8[i] = 1000000.0f;
        m_fe38[i] = 0.1f;
        rglMeta_mesh &meta = m_meta_meshes[i];
        meta.clear_mesh_links_nomaterial();
        rglWindow_reset_block_layout::block *blk =
            (rglWindow_reset_block_layout::block *)((char *)this + 0x8508 + i * 0x3d0);
        long long d = (long long)blk->list_b_end - (long long)blk->list_b_begin;
        if ((d >> 2) * 0xcccccccccccccccdLL != 0)
            blk->list_b_end = blk->list_b_begin;
        d = (long long)blk->list_c_end - (long long)blk->list_c_begin;
        if ((d >> 3) * 0xaaaaaaaaaaaaaaabLL != 0)
            blk->list_c_end = blk->list_c_begin;
        d = (long long)blk->list_a_end - (long long)blk->list_a_begin;
        if ((d >> 1) * 0xaaaaaaaaaaaaaaabLL != 0)
            blk->list_a_end = blk->list_a_begin;
        d = (long long)blk->list_e_end - (long long)blk->list_e_begin;
        if ((d >> 3) * 0x8e38e38e38e38e39LL != 0)
            blk->list_e_end = blk->list_e_begin;
        if (((long long)blk->list_d_end - (long long)blk->list_d_begin) >> 5 != 0)
        {
            for (char *e = blk->list_d_begin; e != blk->list_d_end; e += 0x20)
            {
                char *owned = *(char **)(e + 8);
                if (owned)
                    delete owned;
            }
            blk->list_d_end = blk->list_d_begin;
        }
        blk->zero_qword = 0;
    }
    basic_game.m_81d0 = true;
}

// WBRE_EQUIV _ZN17rglWindow_manager25set_overlay_mesh_positionERK7rglVec2i: same clamps,
// bounding-box adjustments and flag-1/2 mode store; GCC hoists the mode=1 store and the
// constant loads and allocates the scaling block's registers differently (615 vs 629 bytes)
void rglWindow_manager::set_overlay_mesh_position(const rglVec2 &pos, int flag)
{
    m_4e78 = pos.x;
    m_4e7c = pos.y;
    m_4e80 = 1.0f;
    if (pos.x > 0.95f)
        m_4e78 = 0.95f;
    else if (pos.x < 0.05f)
        m_4e78 = 0.05f;
    if (m_overlay_mesh)
    {
        rglVec3 min;
        rglVec3 max;
        m_overlay_mesh->compute_bounding_box(min, max, false);
        if (m_4e78 + min.x < 0.011f)
            m_4e78 = 0.011f - min.x;
        else if (m_4e78 + max.x > 0.989f)
            m_4e78 = 0.989f - max.x;
        if (m_4e7c + min.y < 0.011f)
            m_4e7c = 0.011f - min.y;
        else if (m_4e7c + max.y > 0.739f)
            m_4e7c = 0.739f - max.y;
        float height = max.y - min.y;
        if (height > 0.728f)
        {
            float ratio = 0.728f / height;
            m_4e80 = ratio;
            m_4e7c = 0.011f - min.y * ratio;
        }
    }
    if (flag == 1 || (flag == 2 && overlay_position_mode == 1))
    {
        if (m_4ea0 && (m_4ea1 || m_feb8 <= 0.5f))
        {
            float scale = (float)m_c38 / ((float)m_client_height / m_c00);
            // x86 maxss: 1.0 wins unless the comparison is false (NaN keeps NaN).
            if (1.0f > scale)
                scale = 1.0f;
            m_4e78 = (m_4e78 - 0.5f) * scale + 0.5f;
        }
        overlay_position_mode = 1;
    }
    else
        overlay_position_mode = 0;
}

void rglWindow_manager::set_mouse_visible(bool visible)
{
    m_mouse_visible = visible;
    SDL_ShowCursor(visible);
    SDL_SetRelativeMouseMode(!visible);
}

void rglWindow_manager::restore_mouse_visible() {}

void rglWindow_manager::build_debug_objects_mesh() {}

void rglWindow_manager::post_qued_msg_line(const rglString &text, int color)
{
    if (!basic_game.m_81d0 || m_ff50 > 31)
        return;
    int index = (m_ff50 + m_ff54) % 32;
    m_ff58[index] = text;
    m_11258[index] = color;
    m_ff50++;
}

void rglWindow_manager::play_click_sound()
{
    struct Props
    {
        int *m_0;
        int m_8;
        int m_c;
        int m_10;
        int m_14;
        int m_18;
        int m_1c;
        float m_20;
        int m_24;
    } props;
    props.m_0 = 0;
    props.m_c = 0;
    props.m_10 = 0;
    props.m_14 = 0;
    props.m_18 = 0;
    props.m_20 = 1.0f;
    props.m_24 = 0;
    props.m_8 = m_4e9c;
    rglSound *sound = rgl_sound_manager.get_sound(m_4e9c);
    sound->play_sound(reinterpret_cast<rglSound_properties *>(&props));
}

template <class T> static inline void rgl_safe_delete(T *&p)
{
    if (p)
    {
        delete p;
        p = 0;
    }
}

// WBRE_EQUIV _ZN17rglWindow_manager9clear_allEv: same size; only compare-operand order in the
// inlined child/popup delete loops and one hoisted zeroing in the lod destroy differ
void rglWindow_manager::clear_all()
{
    basic_game.m_81d0 = true;
    m_ff3c = true;
    m_ff3d = true;
    m_c00 = 0.75f;
    m_18 = 0;
    m_c08.start_msec = rgl_cur_msec[m_c08.type] - 100000;
    m_c18.start_msec = rgl_cur_msec[m_c18.type] - 100000;
    m_c28.start_msec = rgl_cur_msec[m_c28.type] - 100000;
    m_overlay_start_msec = rgl_cur_msec[m_overlay_timer_type] - 100000;
    rgl_delete_elements(m_popups);
    m_popups.erase(m_popups.begin(), m_popups.end());
    rgl_safe_delete(m_c50);
    set_overlay_mesh(0, true);
    if (m_c78)
        delete m_c78;
    m_c78 = 0;
    m_4e94 = 0;
    m_4e99 = false;
    m_tutorial_message_mesh.render_flags = 0;
    m_tutorial_message_bg.render_flags = 0;
    m_4ea1 = false;
    m_4ea2 = false;
    m_4ea0 = rgl_config.m_0x150 != 0;
    m_render_context_050.m_at_0x21c = 0;
    m_4ea3 = true;
    m_c49 = true;
    m_c58 = -1.0f;
}

extern float rgl_debug_vector[4];

// WBRE_EQUIV _ZN17rglWindow_manager24update_ping_samples_meshEv: same ping-quad vertices/UVs,
// ring-buffer line samples and face resize; GCC folds the UV 0.0 additions, keeps this in
// rbp/r14 and spills two more locals, leaving the body 13B shorter (1427 vs 1440)
void rglWindow_manager::update_ping_samples_mesh()
{
    if (!m_11358)
        return;

    m_ping_mesh.set_material(rgl_rm.get_ui_font_material());
    m_ping_mesh.clear();

    if (m_ping_mesh.vertex_data_id != 1)
    {
        m_ping_mesh.vertex_data_id = 1;
        m_ping_mesh.sorting_key_valid = false;
    }
    if (m_ping_mesh.f_2c4 != 1)
    {
        m_ping_mesh.f_2c4 = 1;
        m_ping_mesh.sorting_key_valid = false;
    }

    unsigned int color = 0xaa201018;
    rglVec2 uv;
    uv.x = 0.78f;
    uv.y = 0.45f;
    rglTrueVec3 normal;
    normal.x = 0.0f;
    normal.y = 0.0f;
    normal.z = 1.0f;
    unsigned int flag = 0;

    rglTrueVec3 pos;
    float scale = 1.0f / ((rgl_debug_vector[1] + 1.0f) * 300.0f);

    pos.x = 0.02f;
    pos.y = 0.512f;
    pos.z = -0.01f;
    int v0 = m_ping_mesh.add_vertex(pos);
    pos.x = 0.16499999f;
    pos.y = 0.512f;
    pos.z = -0.01f;
    int v1 = m_ping_mesh.add_vertex(pos);
    pos.x = 0.16499999f;
    pos.y = 0.607f;
    pos.z = -0.01f;
    int v2 = m_ping_mesh.add_vertex(pos);
    pos.x = 0.02f;
    pos.y = 0.607f;
    pos.z = -0.01f;
    int v3 = m_ping_mesh.add_vertex(pos);

    int c0 = m_ping_mesh.add_face_corner(v0, uv, color, normal, flag);
    uv.x = 0.78f + 0.0f;
    uv.y = 0.45f;
    int c1 = m_ping_mesh.add_face_corner(v1, uv, color, normal, flag);
    uv.x = 0.78f + 0.0f;
    uv.y = 0.45f;
    int c2 = m_ping_mesh.add_face_corner(v2, uv, color, normal, flag);
    uv.x = 0.78f;
    uv.y = 0.45f;
    int c3 = m_ping_mesh.add_face_corner(v3, uv, color, normal, flag);

    if (!m_ping_mesh.has_own_vertices)
    {
        m_ping_mesh.deform_weights = m_ping_mesh.base_mesh->deform_weights;
        m_ping_mesh.has_own_vertices = true;
    }
    if (!m_ping_mesh.has_own_vertices)
    {
        m_ping_mesh.deform_weights = m_ping_mesh.base_mesh->deform_weights;
        m_ping_mesh.has_own_vertices = true;
    }
    int n = (int)m_ping_mesh.deform_weights.size();
    m_ping_mesh.deform_weights.resize(n + 1);
    m_ping_mesh.deform_weights[n].a = (unsigned short)c0;
    m_ping_mesh.deform_weights[n].b = (unsigned short)c1;
    m_ping_mesh.deform_weights[n].c = (unsigned short)c2;

    if (!m_ping_mesh.has_own_vertices)
    {
        m_ping_mesh.deform_weights = m_ping_mesh.base_mesh->deform_weights;
        m_ping_mesh.has_own_vertices = true;
    }
    n = (int)m_ping_mesh.deform_weights.size();
    m_ping_mesh.deform_weights.resize(n + 1);
    m_ping_mesh.deform_weights[n].a = (unsigned short)c0;
    m_ping_mesh.deform_weights[n].b = (unsigned short)c2;
    m_ping_mesh.deform_weights[n].c = (unsigned short)c3;

    m_ping_mesh.f_2cc = true;
    m_ping_mesh.f_2ec = true;

    float x = 0.02f;
    int index = m_11354;
    for (int i = 0; i < 25; i++)
    {
        float next_x = x + 0.005f;
        index = index % 25;
        int prev = index - 1;
        if (prev < 0)
            prev = 0;
        if (m_11354 - 1 == prev)
            prev = 0;

        rglVec3 a;
        a.x = x;
        a.y = (float)m_ping_samples[prev] * scale * 0.075f + 0.512f;
        a.z = 0.0f;
        rglVec3 b;
        b.x = next_x;
        b.y = (float)m_ping_samples[index] * scale * 0.075f + 0.512f;
        b.z = 0.0f;
        float line_scale = 0.0016f;
        static const unsigned int line_color = 0xff00ff00;
        m_ping_mesh.add_line(a, b, line_color, line_scale);
        index++;
        x = next_x;
    }

    m_ping_mesh.f_2cc = true;
    m_ping_mesh.f_2ec = true;
}

// The engine's "is the UI text Russian" flag: an unnamed .bss byte eight bytes
// below rgl_need_to_reset_device (the same byte yes_no_window.h spells
// yes_no_ru_flag), addressed through that neighbour so the reference keeps the
// engine's absolute location.
extern bool rgl_need_to_reset_device;
#define ru_text_flag (*(char *)((char *)&rgl_need_to_reset_device - 8))

extern rglFont *rgl_default_font;

// Adds one line to the on-screen message log. Long lines are split at the last
// space inside the first 80 characters and each half posted again; the drawn
// text goes into the round-robin slot m_4eb4 selects.
// WBRE_EQUIV _ZN17rglWindow_manager17post_message_lineERK9rglStringRKiRKb: same source (ru-text cleanup, the >100
// message-list trim, the 80-char space wrap recursion, the round-robin slot draw, the bounding-box/height
// accumulator and the log push_back); GCC 5.4 inlines std::vector<rglString>::_M_erase (the target calls the weak
// copy), duplicates the trim test into the wrap branch and spills more locals (+187B)
void rglWindow_manager::post_message_line(const rglString &text, const int &color, const bool &flag)
{
    if (!basic_game.m_81d0)
        return;

    rglString line;
    if (!ru_text_flag || flag)
    {
        rglString cleaned = text.remove_capped_parts();
        line = cleaned;
    }
    else
    {
        line = text;
        basic_game.subprocess_text_for_ru(line);
        rglString cleaned = line.remove_capped_parts();
        line = cleaned;
    }

    while (m_msg_strings.size() > 100)
        m_msg_strings.erase(m_msg_strings.begin());

    if (line.get_length() > 0x50)
    {
        int index = 0;
        int cut = 0;
        while (true)
        {
            cut = index;
            int found = line.search_char(' ', index + 1);
            if (found > 0x4f)
                break;
            index = found;
        }
        if (cut > 0)
        {
            rglString head = line.get_substring(0, cut);
            rglString tail = line.get_substring(cut + 1, line.get_length());
            post_message_line(head, color, false);
            post_message_line(tail, color, false);
            return;
        }
    }

    int slot = (m_4eb4 + 31) % 32;
    m_4eb4 = slot;

    rglMeta_mesh &meta = m_meta_meshes[slot];
    rglVec2 text_size;
    text_size.x = 0.017f;
    text_size.y = 0.017f;
    // y = -0.03, glyph size, white, x = 0.02, wrap width 0.8, no flags, 30% opacity.
    rgl_default_font->draw_text_with_image(line, -0.03f, text_size, meta, 0xffffffffu, 0.02f, 0.8f, 0u, 0.3f);

    rglMesh &window_mesh = m_window_meshes[slot];
    window_mesh.clear();
    rglMatrix_frame frame;
    frame.identity();
    rglMesh *mesh = meta.lods[0].meshes[0];
    window_mesh.add_mesh_aux(mesh, frame, -1, 0xffffffffu, false);

    m_msg_colors[slot] = color;
    m_fdb8[slot] = 0;
    mesh->recompute_bounding_box();
    float height = mesh->f_394.b.y - mesh->f_394.a.y;
    m_fe38[slot] = height;
    m_4eb0 += height;

    mesh->set_material(rgl_rm.get_ui_font_material());
    window_mesh.set_material(rgl_rm.get_ui_font_background_material());

    m_msg_strings.push_back(text);
}

// WBRE_WIP _ZN17rglWindow_manager26post_message_line_killfeedERK9rglStringRKiRKb: same source (ru-text cleanup, the >100 [demoted seed=0xeab75fcc92a7af69: run #60 (m8:0x20c2048=0): call #12 differs: target=_ZN9rglStringC1EPKc((('stack', b'\x00\x00\x80?\x00\x00\x00\x00'), ('r]
// message-list trim, the 80-char space wrap recursion, the round-robin slot draw, the bounding-box/height
// accumulator and the log push_back), only remove_capped_parts_except_img replaces remove_capped_parts); GCC 5.4
// inlines std::vector<rglString>::_M_erase (the target calls the weak copy), duplicates the trim test into the wrap
// branch and spills more locals (+187B)
void rglWindow_manager::post_message_line_killfeed(const rglString &text, const int &color, const bool &flag)
{
    if (!basic_game.m_81d0)
        return;

    rglString line;
    if (!ru_text_flag || flag)
    {
        rglString cleaned = text.remove_capped_parts_except_img();
        line = cleaned;
    }
    else
    {
        line = text;
        basic_game.subprocess_text_for_ru(line);
        rglString cleaned = line.remove_capped_parts_except_img();
        line = cleaned;
    }

    while (m_msg_strings.size() > 100)
        m_msg_strings.erase(m_msg_strings.begin());

    if (line.get_length() > 0x50)
    {
        int index = 0;
        int cut = 0;
        while (true)
        {
            cut = index;
            int found = line.search_char(' ', index + 1);
            if (found > 0x4f)
                break;
            index = found;
        }
        if (cut > 0)
        {
            rglString head = line.get_substring(0, cut);
            rglString tail = line.get_substring(cut + 1, line.get_length());
            post_message_line_killfeed(head, color, false);
            post_message_line_killfeed(tail, color, false);
            return;
        }
    }

    int slot = (m_4eb4 + 31) % 32;
    m_4eb4 = slot;

    rglMeta_mesh &meta = m_meta_meshes[slot];
    rglVec2 text_size;
    text_size.x = 0.017f;
    text_size.y = 0.017f;
    // y = -0.03, glyph size, white, x = 0.02, wrap width 0.8, no flags, 30% opacity.
    rgl_default_font->draw_text_with_image(line, -0.03f, text_size, meta, 0xffffffffu, 0.02f, 0.8f, 0u, 0.3f);

    rglMesh &window_mesh = m_window_meshes[slot];
    window_mesh.clear();
    rglMatrix_frame frame;
    frame.identity();
    rglMesh *mesh = meta.lods[0].meshes[0];
    window_mesh.add_mesh_aux(mesh, frame, -1, 0xffffffffu, false);

    m_msg_colors[slot] = color;
    m_fdb8[slot] = 0;
    mesh->recompute_bounding_box();
    float height = mesh->f_394.b.y - mesh->f_394.a.y;
    m_fe38[slot] = height;
    m_4eb0 += height;

    mesh->set_material(rgl_rm.get_ui_font_material());
    window_mesh.set_material(rgl_rm.get_ui_font_background_material());

    m_msg_strings.push_back(text);
}

// The tutorial message: rebuild the text mesh when the text, the colour or the
// position changed, then size the background quad to the text's bounding box.
// WBRE_EQUIV _ZN17rglWindow_manager25set_tutorial_message_textERK9rglStringRKiS4_: same copy/ru-text
// prefix, same regenerate condition, same add_text arguments and base-mesh walk; only GCC codegen
// differs (the two saved-position floats stored as separate movss instead of one qword copy, the
// walk loop rotated/unrolled, register allocation and the extra length reload) (935 vs 888 bytes)
void rglWindow_manager::set_tutorial_message_text(const rglString &text, const int &color,
                                                  const int &duration)
{
    rglString line(text);
    if (ru_text_flag)
        basic_game.subprocess_text_for_ru(line);
    if (!line.same_as(m_tutorial_message_text) || m_tutorial_color != color ||
        m_tutorial_pos_x != m_tutorial_pos_x_saved || m_tutorial_pos_y != m_tutorial_pos_y_saved)
    {
        m_tutorial_message_mesh.material = rgl_rm.get_ui_font_material();
        m_tutorial_message_mesh.clear();
        if (line.length > 0)
        {
            rglVec2 size;
            size.x = m_tutorial_pos_x;
            size.y = m_tutorial_pos_y;
            float x = 0.0f;
            unsigned int flags = m_tutorial_wrap == 0 ? 0x100u : 0x110u;
            rgl_default_font->add_text(line, x, size, m_tutorial_message_mesh, color, -0.35f, 0.35f, flags,
                                       0.3f);
        }
        m_tutorial_message_text = line;
        m_tutorial_color = color;
    }
    m_tutorial_pos_x_saved = m_tutorial_pos_x;
    m_tutorial_pos_y_saved = m_tutorial_pos_y;
    if (line.length > 0)
    {
        m_tutorial_message_mesh.render_flags = 1;
        m_tutorial_message_bg.render_flags = 1;
        m_tutorial_message_mesh.recompute_bounding_box();
        rglMesh *mesh = &m_tutorial_message_bg;
        if (!mesh->has_own_faces)
        {
            do
                mesh = mesh->base_mesh;
            while (!mesh->has_own_faces);
        }
        if (mesh->mesh_vertices.size() != 0)
        {
            rglVec2 a;
            a.x = -0.37f;
            a.y = m_tutorial_message_mesh.f_394.a.y - 0.02f;
            rglVec2 b;
            b.x = 0.37f;
            b.y = m_tutorial_message_mesh.f_394.b.y + 0.02f;
            mesh->rescale_mesh_2d(a, b);
        }
    }
    else
    {
        m_tutorial_message_mesh.render_flags = 0;
        m_tutorial_message_bg.render_flags = 0;
    }
    if (!m_tutorial_message_bg.material)
        m_tutorial_message_bg.material = rgl_rm.get_ui_font_material();
    m_tutorial_shown = duration > 0;
    m_tutorial_start_msec =
        rgl_cur_msec[m_tutorial_timer_type] - (unsigned long)(int)((float)(-duration) * 100000.0f);
}
