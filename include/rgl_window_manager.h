// Reconstructed engine window manager singleton: the message log entry point
// the script interpreter reports errors through, and the client height the
// graphics scissor setter reads.

#ifndef WBRE_RGL_WINDOW_MANAGER_H
#define WBRE_RGL_WINDOW_MANAGER_H

#include "../src/rgl/rgl_entity.h"
#include "../src/rgl/rgl_string.h"

class rglWidget_base;

extern unsigned long rgl_cur_msec[5]; // per timer type

struct rglWindow_manager
{
    // Add a line to the on-screen message log.
    void post_message_line(const rglString &text, const int &color, const bool &flag);
    void post_qued_msg_line(const rglString &text, int color);
    void play_click_sound();
    void dispatch_message(int event);
    void set_mouse_visible(bool visible);
    void restore_mouse_visible();
    void build_debug_objects_mesh();
    void clear_all();
    void display();

    // Replace the overlay (tooltip) mesh; clear_lines also blanks its text lines.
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

    char pad_0[0x18];     // 0x00
    rglWidget_base *m_18; // 0x18 focused widget
    char pad_20[0xc3c - 0x20];
    int m_client_height;                // 0xc3c
    char pad_c40[0xc48 - 0xc40];        // 0xc40
    bool m_mouse_visible;               // 0xc48
    char pad_c49[0xc60 - 0xc49];        // 0xc49
    rglMesh *m_overlay_mesh;            // 0xc60
    int m_overlay_timer_type;           // 0xc68
    char pad_c6c[0xc70 - 0xc6c];        // 0xc6c
    unsigned long m_overlay_start_msec; // 0xc70
    char pad_c78[0x1050 - 0xc78];
    rglString m_overlay_lines[80]; // 0x1050
    char pad_3fd0[0x42a0 - 0x3fd0];
    int m_overlay_42a0;   // 0x42a0
    int m_overlay_42a4;   // 0x42a4
    float m_overlay_42a8; // 0x42a8
    char pad_42ac[0x4e6c - 0x42ac];
    unsigned int m_overlay_color;    // 0x4e6c
    unsigned int m_overlay_bg_color; // 0x4e70
    char pad_4e74[0x4e90 - 0x4e74];
    int m_overlay_4e90; // 0x4e90
    char pad_4e94[0x4e99 - 0x4e94];
    bool m_4e99; // 0x4e99
    char pad_4e9a[0x4e9c - 0x4e9a];
    int m_4e9c;  // 0x4e9c click sound id
    bool m_4ea0; // 0x4ea0
    bool m_4ea1; // 0x4ea1
    char pad_4ea2[0x4ea8 - 0x4ea2];
    int m_mouse_wheel; // 0x4ea8 accumulated wheel delta this frame
    char pad_4eac[0xfeb8 - 0x4eac];
    float m_feb8; // 0xfeb8
    char pad_febc[0xff50 - 0xfebc];
    int m_ff50;           // 0xff50 msg head
    int m_ff54;           // 0xff54 msg tail
    rglString m_ff58[32]; // 0xff58 msg strings (32 * 0x98 = 0x1300)
    int m_11258[32];      // 0x11258 msg colors
};

extern rglWindow_manager rgl_window_manager;

#endif
