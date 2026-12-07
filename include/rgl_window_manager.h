// Reconstructed engine window manager singleton: the message log entry point
// the script interpreter reports errors through, and the client height the
// graphics scissor setter reads.

#ifndef WBRE_RGL_WINDOW_MANAGER_H
#define WBRE_RGL_WINDOW_MANAGER_H

#include <vector>

#include "../src/rgl/rgl_entity.h"
#include "../src/rgl/rgl_render_context.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_timer.h"

class rglWidget_base;
class rglPopup;

// Window-manager events, as posted by rglWidget_base::add_event().
enum rglWindow_event
{
    RGL_WINDOW_EVENT_NONE = 0
};

extern unsigned long rgl_cur_msec[5]; // per timer type
extern float rgl_dt[5];               // frame time in seconds, per timer type

// View over the window manager's queued-message ring (0xff50..0x11257): the
// count and the tail index sit immediately before the string array, and
// pop_msg_line_que() walks it through a pointer to this view.
struct rglMsg_que
{
    int count;           // 0xff50 queued lines
    int tail;            // 0xff54 next line to read
    rglString lines[32]; // 0xff58 the queued lines
};

struct rglWindow_manager
{
    // Add a line to the on-screen message log.
    void post_message_line(const rglString &text, const int &color, const bool &flag);
    // Same, but keeps <img=...> tags intact while trimming capitalised runs.
    void post_message_line_killfeed(const rglString &text, const int &color, const bool &flag);
    void post_qued_msg_line(const rglString &text, int color);
    void pop_msg_line_que()
    {
        rglString line;
        rglMsg_que *que = reinterpret_cast<rglMsg_que *>(&m_ff50);
        while (que->count)
        {
            line = que->lines[que->tail];
            bool flag = false;
            int color = m_11258[que->tail];
            que->count--;
            que->tail = (que->tail + 1) % 32;
            post_message_line(line, color, flag);
        }
    }
    void play_click_sound();
    void add_overlay_mesh_line(const rglString &text, float line_height, unsigned int color, bool flag);
    void set_overlay_mesh_position(const rglVec2 &pos, int flag);
    // Body of dispatch_message() lives in rgl_window_manager_dispatch.h (needs the widget types).
    void dispatch_message(rglWindow_event event);
    // Body of tick() lives in rgl_window_manager_tick.h (needs the widget types).
    void tick(float);
    // Out of line elsewhere; declared for tick()'s tutorial refresh.
    void set_tutorial_message_text(const rglString &text, const int &a, const int &b);
    void set_mouse_visible(bool visible);
    void restore_mouse_visible();
    void build_debug_objects_mesh();
    void update_ping_samples_mesh();
    void add_context_menu_mesh_line(const rglString &text, float line_height, unsigned int color);
    void build_matte_mesh(); // body in rgl_window_manager_matte.h (needs rglResource_manager)
    // Body omitted: the target keeps its two rgl_rm.get_ui_font_material() calls
    // out of line, but with this header's inline body GCC 5.4 inlines them here
    // (and the inlined copy diverges under the equivalence runner). Declared only.
    void set_tutorial_message_bg(rglMesh *mesh)
    {
        m_tutorial_message_bg.clear();
        if (!mesh)
            return;
        rglMatrix_frame frame;
        frame.identity();
        m_tutorial_message_bg.add_mesh_aux(mesh, frame, -1, 0xffffffff, false);
        m_tutorial_message_bg.material = mesh->material;
        if (!m_tutorial_message_bg.has_own_faces)
            m_tutorial_message_bg.ensure_local();
        for (size_t i = 0; i < m_tutorial_message_bg.face_corners.size(); i++)
            m_tutorial_message_bg.face_corners[i].u0 = 0xaa000000;
        m_tutorial_message_bg.f_2cc = true;
    }
    void clear_all();
    void display();
    void init();

// Replace the overlay (tooltip) mesh; clear_lines also blanks its text lines.
#ifndef WBRE_NO_INLINE_SET_OVERLAY_MESH
    void set_overlay_mesh(rglMesh *mesh, bool clear_lines)
    {
        m_overlay_start_msec = rgl_cur_msec[m_overlay_timer_type];
        if (m_overlay_mesh)
            delete m_overlay_mesh;
        if (!mesh)
        {
            m_overlay_color = 0xffffffff;
            m_overlay_bg_color = 0xff101010;
        }
        if (clear_lines)
        {
            for (int i = 0; i < 80; i++)
                m_overlay_lines[i] = "";
            m_overlay_42a4 = 0;
            m_overlay_42a8 = -0.03f;
        }
        m_overlay_42a0 = 0;
        m_overlay_mesh = mesh;
        m_overlay_4e90 = 0;
    }
#else
    void set_overlay_mesh(rglMesh *mesh, bool clear_lines);
#endif

    // Body in rgl_window_manager_dtor.h: the member teardown inlines ~rglMeta_mesh,
    // which lives in rgl_mesh_lod.h, and that header drags in the resource manager
    // (and with it the D3D surface types) - far too heavy for every context that
    // only needs the layout.
    ~rglWindow_manager();

    std::vector<rglPopup *> m_popups; // 0x00
    rglWidget_base *m_18;             // 0x18 focused widget
    rglVec2 m_mouse_pos;              // 0x20 normalized mouse position
    float m_28;                       // 0x28 edge-drag x delta this frame
    float m_2c;                       // 0x2c edge-drag y delta this frame
    float m_30;                       // 0x30 edge-drag x accumulator
    float m_34;                       // 0x34 edge-drag y accumulator
    rglVec2 m_prev_mouse_pos;         // 0x38 previous frame mouse position
    int m_40;                         // 0x40 copy of m_ff48
    int m_44;                         // 0x44 copy of m_ff4c
    char pad_48[0x50 - 0x48];
    rglRender_context m_render_context_050; // 0x50 (0x320)
    rglRender_context m_render_context_370; // 0x370
    rglRender_context m_render_context_690; // 0x690
    char pad_9b0[0xc00 - 0x9b0];
    float m_c00;                        // 0xc00
    rglTimer m_c08;                     // 0xc08
    rglTimer m_c18;                     // 0xc18
    rglTimer m_c28;                     // 0xc28
    int m_c38;                          // 0xc38
    int m_client_height;                // 0xc3c
    float m_c40;                        // 0xc40
    float m_c44;                        // 0xc44
    bool m_mouse_visible;               // 0xc48
    bool m_c49;                         // 0xc49
    rglMeta_mesh *m_c50;                // 0xc50
    float m_c58;                        // 0xc58
    rglMesh *m_overlay_mesh;            // 0xc60
    int m_overlay_timer_type;           // 0xc68
    unsigned long m_overlay_start_msec; // 0xc70
    rglMesh *m_c78;                     // 0xc78
    rglMesh m_context_menu_mesh;        // 0xc80
    rglString m_overlay_lines[80];      // 0x1050
    char pad_3fd0[0x42a0 - 0x3fd0];
    int m_overlay_42a0;   // 0x42a0
    int m_overlay_42a4;   // 0x42a4
    float m_overlay_42a8; // 0x42a8
    char pad_42ac[0x42b0 - 0x42ac];
    rglMesh m_matte_mesh;            // 0x42b0
    rglMesh *m_matte_corners[4];     // 0x4680 frame corner meshes
    rglMesh m_tutorial_message_bg;   // 0x46a0
    rglMesh m_tutorial_message_mesh; // 0x4a70 (0x3d0)
    char pad_4e40[0x4e48 - 0x4e40];
    float m_tutorial_pos_x;        // 0x4e48
    float m_tutorial_pos_y;        // 0x4e4c
    unsigned char m_tutorial_wrap; // 0x4e50 text wrap flag
    char pad_4e51[0x4e58 - 0x4e51];
    int m_tutorial_timer_type; // 0x4e58
    char pad_4e5c[0x4e60 - 0x4e5c];
    unsigned long m_tutorial_start_msec; // 0x4e60
    unsigned char m_tutorial_shown;      // 0x4e68
    char pad_4e69[0x4e6c - 0x4e69];
    unsigned int m_overlay_color;    // 0x4e6c
    unsigned int m_overlay_bg_color; // 0x4e70
    bool m_4e74;                     // 0x4e74
    char pad_4e75[0x4e78 - 0x4e75];
    float m_4e78; // 0x4e78 overlay position x (clamped)
    float m_4e7c; // 0x4e7c overlay position y (clamped)
    float m_4e80; // 0x4e80 overlay y scale ratio
    char pad_4e84[0x4e88 - 0x4e84];
    float m_4e88;       // 0x4e88
    float m_4e8c;       // 0x4e8c
    int m_overlay_4e90; // 0x4e90
    float m_4e94;       // 0x4e94
    bool m_4e98;        // 0x4e98
    bool m_4e99;        // 0x4e99
    char pad_4e9a[0x4e9c - 0x4e9a];
    int m_4e9c;  // 0x4e9c click sound id
    bool m_4ea0; // 0x4ea0
    bool m_4ea1; // 0x4ea1
    bool m_4ea2; // 0x4ea2
    bool m_4ea3; // 0x4ea3
    bool m_4ea4; // 0x4ea4
    char pad_4ea5[0x4ea8 - 0x4ea5];
    int m_mouse_wheel;              // 0x4ea8 accumulated wheel delta this frame
    int m_4eac;                     // 0x4eac last key / input code
    float m_4eb0;                   // 0x4eb0 tutorial countdown
    int m_4eb4;                     // 0x4eb4
    rglMeta_mesh m_meta_meshes[32]; // 0x4eb8 (32 * 0x1a8 = 0x3500) -> 0x83b8
    rglMesh m_window_meshes[32];    // 0x83b8 (32 * 0x3d0 = 0x7a00) -> 0xfdb8
    float m_fdb8[32];               // 0xfdb8 per-window value 1000000.0f
    float m_fe38[32];               // 0xfe38 per-window value 0.1f
    float m_feb8;                   // 0xfeb8
    int m_msg_colors[32];           // 0xfebc per-window message text colour

    bool m_ff3c; // 0xff3c
    bool m_ff3d; // 0xff3d
    char pad_ff3e[0xff48 - 0xff3e];
    int m_ff48;                           // 0xff48 copied to m_40 by tick
    int m_ff4c;                           // 0xff4c copied to m_44 by tick
    int m_ff50;                           // 0xff50 msg head
    int m_ff54;                           // 0xff54 msg tail
    rglString m_ff58[32];                 // 0xff58 msg strings (32 * 0x98 = 0x1300)
    int m_11258[32];                      // 0x11258 msg colors
    std::vector<rglString> m_msg_strings; // 0x112d8
    int m_ping_samples[25];               // 0x112f0
    int m_11354;                          // 0x11354
    bool m_11358;                         // 0x11358
    rglMesh m_ping_mesh;                  // 0x11360
    rglString m_tutorial_message_text;    // 0x11730 last drawn tutorial text
    int m_tutorial_color;                 // 0x117c8 its text colour
    float m_tutorial_pos_x_saved;         // 0x117cc
    float m_tutorial_pos_y_saved;         // 0x117d0
};

extern rglWindow_manager rgl_window_manager;

#endif
