// Reconstructed engine window manager singleton: the message log entry point
// the script interpreter reports errors through, and the client height the
// graphics scissor setter reads.

#ifndef WBRE_RGL_WINDOW_MANAGER_H
#define WBRE_RGL_WINDOW_MANAGER_H

#include "../src/rgl/rgl_string.h"

class rglWidget_base;

struct rglWindow_manager
{
    // Add a line to the on-screen message log.
    void post_message_line(const rglString &text, const int &color, const bool &flag);
    void set_mouse_visible(bool visible);
    void restore_mouse_visible();
    void build_debug_objects_mesh();
    void clear_all();

    char pad_0[0x18];     // 0x00
    rglWidget_base *m_18; // 0x18 focused widget
    char pad_20[0xc3c - 0x20];
    int m_client_height;          // 0xc3c
    char pad_c40[0xc48 - 0xc40];  // 0xc40
    bool m_mouse_visible;         // 0xc48
    char pad_c49[0x4e99 - 0xc49]; // 0xc49
    bool m_4e99;                  // 0x4e99
    char pad_4e9a[0x4ea0 - 0x4e9a];
    bool m_4ea0; // 0x4ea0
    bool m_4ea1; // 0x4ea1
    char pad_4ea2[0xfeb8 - 0x4ea2];
    float m_feb8; // 0xfeb8
};

extern rglWindow_manager rgl_window_manager;

#endif
