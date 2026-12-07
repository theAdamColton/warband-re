// rglWindow_manager::tick body.
//
// Weak/inline like the rest of the window manager, but split into its own
// header because it needs the widget types (rgl_widget.h drags in the
// resource manager) and rgl_window_manager.h is included from contexts that
// must not pull them in.

#ifndef WBRE_RGL_WINDOW_MANAGER_TICK_H
#define WBRE_RGL_WINDOW_MANAGER_TICK_H

#include <cmath>
#include <vector>

#include "rgl_window_manager.h"
#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_keys.h"
#include "../src/rgl/rgl_popup.h"
#include "../src/rgl/rgl_widget.h"

extern "C"
{
    int SDL_GetMouseState(int *x, int *y);
    int SDL_GetRelativeMouseState(int *x, int *y);
}

// The last-key description posted by tick() (0x44de5a4 / 0x44de5c0 in the
// target). Defined here so tick()'s TU resolves them; include this header
// from exactly one translation unit.
int last_key_message_pending;
char last_key_message_text[128];

// WBRE_EQUIV _ZN17rglWindow_manager4tickEf: identical field effects, calls and branch semantics (mouse edge-drag accumulation, mouse-button state machine with the same press/release/double-click timers, popup tick loop, countdown/popup-drop and tutorial refresh); GCC 5.4 reorders the prologue stores, swaps the ucomiss operands, folds the empty-string literal differently and lays the shared mouse blocks out rotated (2182 vs 2033 bytes)
inline void rglWindow_manager::tick(float dt)
{
    m_4e74 = false;

    // Clear the event flags of the topmost popup.
    m_popups[m_popups.size() - 1]->clear_events();

    // Edge-drag scrolling: accumulate the previous frame's relative mouse
    // movement while the cursor sits against a screen edge. The target's
    // ucomiss+jb/jbe lowerings take the NaN case down the same path as the
    // in-range values, so the range tests are written unordered-aware.
    float u = m_mouse_pos.x;
    m_28 = 0.0f;
    m_2c = 0.0f;
    if (std::isunordered(u, 0.01f) || u > 0.01f)
    {
        if (std::isunordered(u, 0.99f) || u < 0.99f)
            m_30 = 0.0f;
        else if ((float)rgl_keys.mouse_rel_x > 0.0f)
        {
            m_28 = (float)rgl_keys.mouse_rel_x;
            m_30 += (float)rgl_keys.mouse_rel_x;
        }
    }
    else if ((float)rgl_keys.mouse_rel_x < 0.0f)
    {
        m_28 = (float)rgl_keys.mouse_rel_x;
        m_30 += (float)rgl_keys.mouse_rel_x;
    }
    float v = m_mouse_pos.y;
    if (std::isunordered(v, 0.01f) || v > 0.01f)
    {
        if (std::isunordered(v, 0.74f) || v < 0.74f)
            m_34 = 0.0f;
        else if ((float)rgl_keys.mouse_rel_y < 0.0f)
        {
            m_2c = -(float)rgl_keys.mouse_rel_y;
            m_34 -= (float)rgl_keys.mouse_rel_y;
        }
    }
    else if ((float)rgl_keys.mouse_rel_y > 0.0f)
    {
        m_2c = -(float)rgl_keys.mouse_rel_y;
        m_34 -= (float)rgl_keys.mouse_rel_y;
    }

    // Remember the previous mouse position and the input codes.
    m_prev_mouse_pos = m_mouse_pos;
    m_40 = m_ff48;
    m_44 = m_ff4c;

    int mouse_x;
    int mouse_y;
    unsigned int buttons_word = (unsigned int)SDL_GetMouseState(&mouse_x, &mouse_y);
    m_mouse_pos.x = (float)mouse_x / (float)m_c38;
    m_mouse_pos.y = (1.0f - (float)mouse_y / (float)m_client_height) * m_c00;
    dispatch_message((rglWindow_event)1);
    m_4e98 = false;
    SDL_GetRelativeMouseState(&rgl_keys.sdl_rel_x, &rgl_keys.sdl_rel_y);
    int dx = rgl_keys.sdl_rel_x;
    int dy = rgl_keys.sdl_rel_y;
    if ((dx | dy) != 0)
        dispatch_message((rglWindow_event)1);

    unsigned char buttons = (unsigned char)buttons_word;
    static bool lmouse_down = false;
    static bool rmouse_down = false;
    static bool mmouse_down = false;

    if (buttons & 1)
    {
        if (lmouse_down)
        {
            if (buttons & 4)
                goto middle_button;
            if (rmouse_down)
            {
                dispatch_message((rglWindow_event)0x20);
                rmouse_down = false;
            }
            goto middle_button;
        }
        // Left press.
        dispatch_message((rglWindow_event)0x10);
        // The target converts the 64-bit diff with cvtsi2ss: signed.
        if ((float)(long long)(rgl_cur_msec[m_c08.type] - m_c08.start_msec) / 100000.0f < 0.4f)
            dispatch_message((rglWindow_event)0x200);
        else
            m_c08.start_msec = rgl_cur_msec[m_c08.type];
        lmouse_down = true;
        if (buttons & 4)
            goto middle_button;
        if (rmouse_down)
        {
            dispatch_message((rglWindow_event)0x20);
            rmouse_down = false;
        }
        goto middle_button;
    }
    else
    {
        if (lmouse_down)
        {
            dispatch_message((rglWindow_event)8);
            lmouse_down = false;
        }
        if (buttons & 4)
        {
            // Right press.
            dispatch_message((rglWindow_event)0x40);
            if ((float)(long long)(rgl_cur_msec[m_c18.type] - m_c18.start_msec) / 100000.0f < 0.4f)
                dispatch_message((rglWindow_event)0x400);
            else
                m_c18.start_msec = rgl_cur_msec[m_c18.type];
            rmouse_down = true;
            goto middle_button;
        }
        if (rmouse_down)
        {
            dispatch_message((rglWindow_event)0x20);
            rmouse_down = false;
        }
    }
middle_button:
    if (buttons & 2)
    {
        if (!mmouse_down)
        {
            // Middle press.
            dispatch_message((rglWindow_event)0x100);
            if ((float)(long long)(rgl_cur_msec[m_c28.type] - m_c28.start_msec) / 100000.0f < 0.4f)
                dispatch_message((rglWindow_event)0x800);
            else
                m_c28.start_msec = rgl_cur_msec[m_c28.type];
            mmouse_down = true;
        }
    }
    else if (mmouse_down)
    {
        dispatch_message((rglWindow_event)0x80);
        mmouse_down = false;
    }

    // Store this frame's relative mouse movement for the next tick.
    rgl_keys.mouse_rel_x = dx;
    rgl_keys.mouse_rel_y = dy;
    if (!m_4e98 && rgl_keys.m_c64 != 0)
        dispatch_message((rglWindow_event)1);

    if (m_18 && m_4eac > 0)
        dispatch_message((rglWindow_event)0x1000);

    for (std::vector<rglPopup *>::iterator it = m_popups.begin(); it != m_popups.end(); ++it)
        (*it)->tick(dt);

    // Post the pending last-key description.
    if (last_key_message_pending)
    {
        post_message_line(rglString(last_key_message_text), -1, false);
        last_key_message_pending = 0;
    }

    for (int i = 0; i < 32; i++)
        m_fdb8[i] += dt;

    // Tutorial countdown; when it runs out, drop the topmost popup.
    float countdown = m_4eb0 - dt * 0.1f;
    m_4eb0 = countdown < 0.0f ? 0.0f : countdown;
    if (countdown < 0.0f)
    {
        m_4e98 = true;
        dispatch_message((rglWindow_event)0x20000);
        rglWidget_base *popup = m_popups.back();
        if (popup)
        {
            delete popup;
            m_popups.back() = 0;
        }
        m_popups.pop_back();
        m_4e99 = false;
    }

    // Refresh the tutorial message text once it has been on screen a while.
    if (m_tutorial_shown)
    {
        if (m_tutorial_message_text.length > 0)
        {
            if ((float)(long long)(rgl_cur_msec[m_tutorial_timer_type] - m_tutorial_start_msec) / 100000.0f >
                0.0f)
            {
                // A real NUL-terminated literal: the ctor strlen()s its argument.
                static const char empty_message[] = "";
                rglString text(empty_message);
                set_tutorial_message_text(text, 0, 0);
            }
        }
    }
}

#endif