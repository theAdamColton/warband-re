// Reconstructed engine window manager singleton: the message log entry point
// the script interpreter reports errors through, and the client height the
// graphics scissor setter reads.

#ifndef WBRE_RGL_WINDOW_MANAGER_H
#define WBRE_RGL_WINDOW_MANAGER_H

#include "../src/rgl/rgl_string.h"

struct rglWindow_manager
{
    // Add a line to the on-screen message log.
    void post_message_line(const rglString &text, const int &color, const bool &flag);

    char pad_[0xc3c];    // 0x00
    int m_client_height; // 0xc3c
};

extern rglWindow_manager rgl_window_manager;

#endif
